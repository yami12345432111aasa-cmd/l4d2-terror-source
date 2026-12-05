#!/usr/bin/perl -w
use FindBin;
use threads;
use Thread::Queue;
use Data::Dumper;
use strict;

use lib "$FindBin::Bin/../lib";
use P4Run;

# unbuffer stdout for progress output
local $| = 1;
my $verbose = 0;

# thread parameters
use constant DIR_THREAD_COUNT => 2;
use constant FILE_THREAD_COUNT => 6;
my $idle_count : shared = DIR_THREAD_COUNT;
my @threads = ();
my $queue = new Thread::Queue;
my $dir_queue = new Thread::Queue;

my $change = 0;
my $change_name = "";

if (@ARGV == 2)
{
	my $src = shift @ARGV;
	my $dst = shift @ARGV;

	# Locate or create change list to record changes to
	$change_name = "Integrate To Lower Case: $src to $dst";
	$change = P4Run::FindChange($change_name) || P4Run::NewChange($change_name);

	P4Integrate({$src => $dst}, $change);
}
elsif (@ARGV == 1)
{
	my $branch = shift @ARGV;
	$change_name = "Integrate To Lower Case: $branch";
	$change = P4Run::FindChange($change_name) || P4Run::NewChange($change_name);

	my $views = (P4Run('branch', '-o', $branch))[1];
	my $map = {};
	#print Dumper($views);
	for my $view (@{$views->{View}})
	{
		my ($src, $dst) = split(/\s+/, $view, 2);
		$src =~ s|/\.\.\.||;
		$dst =~ s|/\.\.\.||;
		$map->{$src} = $dst;
	}
	P4Integrate($map, $change);
}
else
{
	die "usage: $0 <branch> | <src> <dst>\n";
}

# print out change list
system('p4', 'change', '-o', $change) if $verbose;
print "CL$change: $change_name\n";
exit 0;

sub P4Integrate
{
	my $map = shift;
	my $change = shift;

	InitThreads();

	for my $src (sort keys %{$map})
	{
		my $dst = $map->{$src};
		print "CL$change: $src -> $dst\n";

		# traverse source tree and integrate files that need to change case
		$dir_queue->enqueue("$src, $src, $dst, $change");
	}

	WaitForThreads();

	for my $src (sort keys %{$map})
	{
		my $dst = $map->{$src};
		# integrate all other files that don't need a case change
		P4Run('integrate', '-c', $change, '-v', "$src/...", "$dst/...");
		print "!" if $verbose;
	}
	print "\n" if $verbose;
}

# Non threaded Find Files Implementation
sub P4FindFiles
{
	my $dir = shift;
	my $func = shift;
	my @files = P4Run("files", "$dir/*");
	map { &$func($_->{depotFile}) } @files;
	my @dirs = P4Run("dirs", "$dir/*");
	map { P4FindFiles($_->{dir}, $func) } @dirs;
	print "." if $verbose;
}

# Threaded Find Files Implementation
sub InitThreads
{
	# spin up file workers
	for (1..FILE_THREAD_COUNT)
	{
		my $thread = threads->create(\&P4FindFilesWorker);
		push @threads, $thread;
	}

	# spin up directory workers
	for (1..DIR_THREAD_COUNT)
	{
		my $thread = threads->create(\&P4FindDirsWorker);
		push @threads, $thread;
	}
}

sub WaitForThreads
{
	# wait here until all directory threads have gone idle
	do { 
		print "$idle_count" if $verbose; 
		sleep(1); 
	} while ($idle_count < DIR_THREAD_COUNT);  
	print "$idle_count" if $verbose;

	# push on magic marker to terminate threads
	$dir_queue->enqueue('DONE');
	$queue->enqueue('DONE');
	for my $thread (@threads) { $thread->join(); }
	print "*" if $verbose;
}

sub P4FindDirsWorker
{
	while (1)
	{
		my $item = $dir_queue->dequeue();
		{ lock($idle_count); $idle_count--}
		if ($item ne 'DONE')
		{
			my ($dir, $src, $dst, $change) = split(", ", $item);
			my @files = P4Run("files", "$dir/*");
			$queue->enqueue(map {"$_->{depotFile}, $src, $dst, $change"} @files);
			my @dirs = P4Run("dirs", "$dir/*");
			$dir_queue->enqueue(map {"$_->{dir}, $src, $dst, $change"} @dirs);
			print "." if $verbose;
		}
		else
		{
			# Encountered magic marker
			# requeue marker and quit
			$dir_queue->enqueue($item);
			last;
		}
		{ lock($idle_count); $idle_count++}
	}
}

sub P4FindFilesWorker
{
	while (1)
	{
		my $item = $queue->dequeue();
		if ($item ne "DONE")
		{
			my ($file, $src, $dst, $change) = split(", ", $item);
			Integrate($src, $dst, $change, $file);
		}
		else
		{
			# Encountered magic marker
			# requeue marker and quit
			$queue->enqueue($item);
			last;
		}
	}

}

sub Integrate
{
	my $src = shift;
	my $dst = shift;
	my $change = shift;
	my $file = shift;

	my $tail = $file;
	$tail =~ s|^$src/||i;
	return unless $tail =~ /[A-Z]/;
	my $new_file = lc "$dst/$tail";

	P4Run('integrate', '-c', $change, '-v', $file, $new_file);
}

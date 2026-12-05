#!/usr/bin/perl -w
use threads;
use Thread::Queue;
use File::Path;
use File::Basename;
use File::Glob qw(:glob);
use strict;

use constant LOG_DIR => '//fileserver/user/xbox/xbox_L4D2/logs';
use constant OUTPUT_DIR => LOG_DIR.'/perf';
use constant ONE_DAY => 24*60*60;
use constant THREAD_COUNT => 4;

local $SIG{__WARN__} = sub
{
	my $tid = threads->tid();
	warn( "$tid: $_[0]" );
};

local $SIG{__DIE__} = sub
{
	my $tid = threads->tid();
	die( "$tid: $_[0]" );
};

my $queue = Thread::Queue->new();
my $out_dir = OUTPUT_DIR;

unless ( @ARGV )
{
	my $dir_prefix = GeneratePrefix( -1*ONE_DAY );
	my $log_dir = LOG_DIR."/*/$dir_prefix";
	$out_dir .= "/$dir_prefix";

	ScanLogDir($log_dir, $queue);
}
else
{
	my $dir_prefix = GeneratePrefix(0);
	$out_dir .= "/$dir_prefix";
	for my $item (@ARGV)
	{
		$queue->enqueue($item) if -f $item;
		if (-d $item)
		{
			$item =~ tr|\\|/|;
			$queue->enqueue(bsd_glob("$item/*"));
		}
	}
}

print "Processing...\n";
SpawnThreads($out_dir, $queue);
JoinThreads();
print "Done.\n";

if ($queue->pending)
{
	die "Threads died prematurely. Still pending work\n";
}



sub SpawnThreads
{
	my $out_dir = shift;
	my $queue = shift;
	
	mkpath($out_dir);
	for (1..THREAD_COUNT)
	{
		threads->create('FilterWorker', $out_dir, $queue);
	}
}

sub JoinThreads
{
	while ( my @threads = threads->list )
	{
		for my $thread ( @threads )
		{
			$thread->join();
		}
	}
}


sub ScanLogDir
{
	my $log_dir = shift;
	my $queue = shift;
	
	print "GLOB: $log_dir*/*\n";
	my @list = bsd_glob( "$log_dir*/*" );
	$queue->enqueue( @list );
}

sub GeneratePrefix
{
	my $offset = shift || 0;
	my $when = ( time + $offset);
	my @time = localtime( $when );
	my $prefix = sprintf("%02d_%02d_%02d", $time[4]+1, $time[3], $time[5] % 100 );
	
	return $prefix;
}

sub FilterWorker
{
	my $out_dir = shift;
	my $queue = shift;
	
	while ( my $file = $queue->dequeue_nb )
	{
		my $basename = basename($file);
		next if -e "$out_dir/$basename";
		open(my $fh, '>', "$out_dir/$basename" );
		unless ( $fh )
		{
			warn "Failed to open $basename for write: $!\n";
			next;
		}

		FilterLog( $file, $fh );
	}
}

sub FilterLog
{
	my $file = shift;
	my $fh = shift;
	
	open( my $log_fh, '<', $file );
	unless ( $log_fh )
	{
		warn "Failed to open log file: $file: $!\n";
		return;
	}
	
	my $start_time = 0;
	my $last_time = 0;
	my $saved_line = "";
	my $min_fps = 0;
	
	while ( my $line = <$log_fh> )
	{
		next unless $line =~ /^(\d\d:\d\d:\d\d)\s+(.*?):\s*(.*)$/;
		my ($timestamp, $class, $msg) = ($1, $2, $3);
		next unless $class eq 'Low Perf Report';

		my ($fps) = ($msg =~ /^(\d+) fps/);		
		my $time = Time2Secs( $timestamp );
		$time += ONE_DAY if ( $time < $last_time ); # clock wrap around?
		
		if ( ($time - $last_time) > 2)
		{
			PrintSummary($fh, $start_time, $last_time, $saved_line);
			
			$start_time = $last_time = $time % ONE_DAY;
			$saved_line = $msg;
			$min_fps = $fps;
		}
		else
		{
			if ( $fps < $min_fps )
			{
				$min_fps = $fps;
				$saved_line = $msg;
			}
			$last_time = $time % ONE_DAY;
		}
	}
	PrintSummary($fh, $start_time, $last_time, $saved_line);
}

sub PrintSummary
{
	my $fh = shift;
	my $start_time = shift;
	my $last_time = shift;
	my $saved_line = shift;
	
	if ( $last_time > 0 )
	{
		my $start = Secs2Time( $start_time );
		my $duration = $last_time - $start_time;
		print $fh "$start $duration secs: $saved_line\n";
	}
}

sub Time2Secs
{
	my $time = shift;
	my ($hh, $mm, $ss) = split( ':', $time, 3);
	my $sec = (($hh * 60) + $mm) * 60 + $ss;
	return $sec;
}

sub Secs2Time
{
	my $secs = shift;
	my $ss = $secs % 60;
	my $mm = ($secs / 60) % 60;
	my $hh = (($secs / 60) / 60) % 24;
	my $time = sprintf("%02d:%02d:%02d", $hh, $mm, $ss);
	return $time;
}

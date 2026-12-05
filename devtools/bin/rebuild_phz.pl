#!perl

use File::Find;
use threads;
use threads::shared;
use Thread::Queue;
use File::Basename;
use Cwd;
use File::Copy;



$SIG{'INT'} = 'INT_handler';


$filesToProcess = new Thread::Queue;


my $numthreads = 8;
my $running :shared;
my $interrupt :shared;
my $processedFiles :shared;
my $skippedFiles :shared;
my $foundFiles :shared;
my $errorFiles :shared;
my @errorArray :shared;
$running = 1;
$interrupt = 0;
$processedFiles = 0;
$skippedFiles = 0;
$foundFiles = 0;
$errorFiles = 0;

for( $i = 0; $ i < $numthreads; $i++ )
{
	my $thr = threads->create(\&FilterFiles );
}

find( \&VisitFile, cwd );

$running = 0;

foreach my $thr (threads->list())
{
	$thr->join();
}

my $pnd = $filesToProcess->pending();
if ($errorFiles > 0)
{
	print "ERROR: $errorFiles errored out:\n";
	for( $i = 0; $i < 10 and $i < scalar(@errorArray); ++$i )
	{
		print $errorArray[$i]."\n";
	}
}
print "Done: $processedFiles processed, $skippedFiles skipped, $foundFiles found, $pnd still pending\n";


sub VisitFile
  {
	return unless -f $_ and $_ =~ /\.qc$/;
	open( MYFILE, "$_" ) || die "can't open $_";
	my $hasCollisionModel = 0, $hasPhysSkin = 0;
	while( $line = <MYFILE> )
	  {
		if ( substr($line,0,2) eq "//" )
		{
			next;
		}
#		if ( $line =~ /physskin/ )
#		{
#			$hasPhysSkin = 1;
#			last;
#		};
		if ( $line =~ /collisionmodel/ )		
		  {
			$hasCollisionModel = 1;
		  };
	  }
	close MYFILE;
	if ( $hasPhysSkin == 0 and $hasCollisionModel == 1 )
	{
		$foundFiles ++;
		$filesToProcess->enqueue( $File::Find::name );
	}
  }


sub FilterFiles
{
	if (!is_shared($interrupt) or !is_shared($running))
	{
		print "thread cannot proceed: failed to share variables\n";
		return;
	}
	while( $interrupt == 0 )
	{
		my $filename = $filesToProcess->dequeue_nb;
		if ( ! $filename )
		{
		  if( $running == 0 )
			{
				print "exit thread\n";				
				return;
			}
		  sleep 1;
		}
		  else
		{
			my $pnd = $filesToProcess->pending();
			my $logfile = $filename . ".phzlog";
			if (-e ( $logfile ) )
			{
				#lock($filesToProcess);
				#print "skipping $filename\n";
				$skippedFiles++;
			}
			else
			{
				{
					lock($filesToProcess);
					print "processing $logfile, $pnd pending\n";
				}
				my $dir = dirname($filename);
				#$dir =~ s/\//\\/g ; # this will replace all / with \ for Windows compatibility
				my $file = basename($filename);
				#my $cmd = "build_phz.bat $dir $file";
				#system $cmd;
				if( 0 == system("studiomdl.exe -chdir \"$dir\" -onlyphz -physlog \"$file\" >> \"$file.tempphzlog\"") )
				{
					move ("$file.tempphzlog", "$file.phzlog");
					$processedFiles++;
				}
				else
				{
					lock(@errorArray);
					print "error processing $filename\n";
					push( @errorArray, $filename );
					$errorFiles++;
				}
			}
		}
	}
	if( $interrupt )
	{
		print "thread interrupted in orderly fashion\n";
	}
}


sub INT_handler {
	$interrupt = 1;
	my $pnd = $filesToProcess->pending();
	print "interrupting, $pnd files in queue\n"
}
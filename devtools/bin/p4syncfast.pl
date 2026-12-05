#!perl

use threads;
use Thread::Queue;
use File::Temp qw/ tempfile tempdir /;

$printQueue = Thread::Queue->new();
$workQueue = Thread::Queue->new();

my $fileListCmd = "p4 2>1 sync -n ".join( " ", @ARGV );

my $p4Options = join( " ", grep( /^\-/, @ARGV ) );

$tmpdir=$ENV{'TMP'};

$tmpdir = "c:" unless ( length( $tmpdir ) );

open( P4, "$fileListCmd |" ) || die "can't run $fileListCmd";
while( <P4> )
  {
	  s@[\n\r]@@g;
	  if (m@(^//.*)\#\d+ - (added as|updating|refreshing)\s+(.*)$@)
	  {
		$numFiles++;
		$workQueue->enqueue( $3 );
	  }
  }
print "$numFiles files to sync\n";


close P4;
$numthreads = 32;

# make a pool of worker threads.
$threads[0] = threads->create( \&printingThread ) ;

for( $i = 1; $i < $numthreads ; $i++ )
  {
	$threads[$i] = threads->create( \&workerFunction );
  }
# wait for all threads to finish
for($i = 1; $i < $numthreads; $i++ )
  {
	$threads[$i]->join();
  }
$printQueue->enqueue( "QUIT" );
$threads[0]->join();

sub printingThread
{
	for(;;)
	{
		my $text = $printQueue->dequeue;
		last if ( $text eq "QUIT" );
		print STDERR $text;
	}
}

sub GuessFileSize
{
	local( $_ ) = @_;
	return ( -s $_ ) if ( -e $_ );
	# otherwise, guess which files are what size
	return 5000000 if ( /\.pdb$/i );
	return 1500 if ( /\.(cpp|h)/i );
	return 300000 if ( /\.(exe)/i );
	return 600000 if ( /\.(dll)/i );
	return 12000000 if ( /\.(bsp)/i );
	return 65536;
}

sub workerFunction
  {
	my $tnum = threads->self()->tid();
	(undef, $filenametmp) = tempfile( "$tmpdir/p4syncfast_$tnum"."_tempXXXXXXXX", OPEN => 0 );
	my $synclist = "";
	my $syncsize = 0;
	while( $workQueue->pending )
	  {
		my $file = $workQueue->dequeue();
		if ( length( $file ) )
		{
			$syncsize += &GuessFileSize( $file );
			$synclist = "$synclist \"$file\"";
			$printQueue->enqueue( sprintf( "%02d:%s", $tnum,"sync $file\n" ) );
			if ( ( length( $synclist ) > 1024 ) || ( $syncsize > 1000 * 1000 ) )
			{
				$syncsize = 0;
				my $cmd = "p4 >$filenametmp sync $p4Options $synclist";
				system( $cmd );
				$synclist = "";
			}
		}
	  }
	if ( length( $synclist ) )
	{
		my $cmd = "p4 >$filenametmp sync $p4Options $synclist";
		system( $cmd );
	}
	unlink $filenametmp;
  }



#!perl

# visit all the .map files, and show the size of each image

use File::Find;

$nTotalImageSize = 0;

find( \&VisitFile, "." );

print "Total module size = $nTotalImageSize\n";

sub VisitFile
  {
	return unless( /_360\.map$/i );
	return if ( $File::Find::name =~ /debug/i );
	my $nModuleSize= 0;
	open( MAPFILE, $_ ) || die "can't open $_";
	while( <MAPFILE> )
	  {
		if (/^\s*Start\s+Length\s+Name\s+Class/ .. /^\s*Address\s+Publics/ )
		  {
			if ( /^\s*\d+:([0-9a-f])+\s+([0-9a-f]+)H\s+/)
			  {
				$nModuleSize += hex( $2 );
			  }
		  }
	  }
	close MAPFILE;
	$nTotalImageSize += $nModuleSize;
	print "$File::Find::name,$nModuleSize\n";
  }

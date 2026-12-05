#!perl

# convert a bsp from version 20 to version 21

use Convert::Binary::C;

my $fName = shift || die "format is bspconvert bspname";

binmode BSPIN;
open( BSPIN, "+<$fName" ) || die "can't open $fName";

binmode BSPIN;

my $header;

my $headerSize = 12 + 64 * 16;

my $nlen = read( BSPIN, $header, $headerSize );

die "can't read $headerSize bytes" unless( $nlen == $headerSize );

local( $ident, $version ) = unpack( "ii", $header );

if ( $version == 20 )
  {
	print STDERR "bump version #\n";
	seek( BSPIN, 4, SEEK_SET );
	print BSPIN pack( "i", 21 );

	# now, rewrite lump descriptors
	for( my $i = 0; $i < 64; $i++ )
	  {
		seek( BSPIN, 8 + $i * 16, SEEK_SET );
		my $lumpDesc;
		read( BSPIN, $lumpDesc, 12 );
		local( $offset, $filelen, $version ) = unpack( "iii", $lumpDesc );
		seek( BSPIN, 8 + $i * 16, SEEK_SET );
		print BSPIN pack( "iii", $version, $offset, $filelen );
	  }
  }


close BSPIN;

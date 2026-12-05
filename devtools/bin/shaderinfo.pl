#! perl

# for the file format info, see shaderformat.txt in utils/shadercompile

use Getopt::Long;

GetOptions( "verbose" => \$verbose,
		  );

my $fname=shift || die "format is:\n\t shaderinfo [ -verbose ] blah.vcs";

# choose proper endian-ness for unpacking dwords


my $unpackFormatChar = "L";
$unpackFormatChar = "N" if ( $fname =~ /\.360\./ );			# byte-swap

open( SHADER, $fname ) || die "can't open $fname";
binmode SHADER;

print "**Shader file info for $fname**\n";
print " File Size : ", -s $fname, "\n";

read( SHADER, $buf, 28 );

( $ver,$ntotal,$ndynamic,$flags,$centroidmask, $nNumUnskippedStaticCombos, $nCRC ) = unpack( $unpackFormatChar x 7, $buf );


print " Version: $ver\nTotal combos: $ntotal\nNum dynamic combos: $ndynamic\nFlags: $flags\nCentroid Mask : $centroidmask\n";
print " Total unskipped non-duplicate static combos:", $nNumUnskippedStaticCombos - 1, "\n";
printf " Crc32 : %08lx\n", $nCRC;


if ( $ver != 6 )
{
	die "I don't know how to handle shader version $ver";
}

for(;;)
{
	read( SHADER, $buf, 4);
	$nStaticComboID = unpack( $unpackFormatChar, $buf );
	last if ( $nStaticComboID == 0xffffffff );

	read( SHADER, $buf, 4 );
	$nFileOffset = unpack( $unpackFormatChar, $buf );
	print "   Static combo $nStaticComboID at file offset $nFileOffset\n" if ( $verbose );
}

read( SHADER, $buf, 8 );

( $nEndOfFileOffset, $nNumDuplicateCombos ) = unpack( $unpackFormatChar x 2, $buf );

printf " Duplicate static combos: $nNumDuplicateCombos (%d%%)\n", (100.0 * $nNumDuplicateCombos / ( $nNumDuplicateCombos + $nNumUnskippedStaticCombos ) );


for( 1..$nNumDuplicateCombos )
{
	read( SHADER, $buf, 8 );
	( $nDestDup, $nSrcDup ) = unpack( $unpackFormatChar x 2, $buf );
	print "   Duplicate static combo - $nDestDup is the same as $nSrcDup and will not be stored\n" if ( $verbose );
}


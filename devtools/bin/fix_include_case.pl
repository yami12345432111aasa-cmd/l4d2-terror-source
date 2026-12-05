#! perl

# given an input text file consisting of copiler error messages, fix errors in #include case

use Cwd;
use File::Find;
use File::Basename;

# first, determine src dir

my $srcdir = getcwd();

unless (
	( $srcdir =~ s@(^.*/src)/.*$@\1@i ) ||
	( $srcdir =~ s@(^.*/src)$@\1@i )
	)
{
	die "can't determine src dir from $srcdir" 
}

# now, scan for .h files

find( \&VisitFile, $srcdir );

# now, parse the errors
while(<>)
  {
	s@[\n\r]@@g;

	if (/^(\S+):(\d+):(\d+):\s+error:\s+(\S+\.[hH]): No such file or directory/ )
	  {
		unless( $already_did{ $1.$4 } )
		  {
			$already_did{$1.$4} = 1;
			my $srcpath = $1;
			my $incpath = $4;
			my $lnum = $2;
			my $maybe = $incfile{lc( $incpath )} || $uncategorizedbase{ lc( $incpath ) };
			if ( length( $maybe ) )
			  {
				print "$incpath -> $maybe for $srcpath\n";
				print `p4 edit $srcpath`;
				if ( -w $srcpath )
				  {
					open( SRCFILE, $srcpath ) || die "can't open $srcpath";
					my @lines=<SRCFILE>;
					close SRCFILE;
					if ( @lines[$lnum-1] =~ s@^(\s*#\s*include\s+[\<\"])$incpath@\1$maybe@ )
					  {
						print "new inc line = @lines[$lnum-1]\n";
						open( SRCOUT, ">$srcpath" ) || die "can't open $srcpath for output";
						print SRCOUT @lines;
						close SRCOUT;
					  }
				  }
			  }
			else
			  {
				print "Don't know how to fix $incpath in $srcpath\n";
			  }
		  }
	  }
  }

sub VisitFile
  {
	return unless( /\.h$/i );
	# try to convert to relative
	local( $_ ) = $File::Find::name;
	my $base = basename( $_ );

	$uncategorizedbase{lc($base)} = $base;
	return unless( m@/(public|common)/@ );

	$incfile{lc($base)} = $base;
	
	# also, record with one deep
	my $pubrel = $_;
	$pubrel =~s@^.*/(public|common)/@@;
	$incfile{lc($pubrel)} = $pubrel;
  }


#!/usr/bin/perl

# in order to work around the linux case problem without using steam
# to populate your tree (i.e. when going through perforce), you can
# use this script on your game directory.  what it does is find every
# filename containing and upper case filename, and create a symbolic
# link with the lower case name.

use File::Find;
use File::Path;
use File::Basename;
use Cwd 'abs_path';
use strict;

# handle the directories, making lower case versions
finddepth({ wanted =>\&ProcessDir, no_chdir=>1 },"." );

# first, create links for all files that have upper case in their names
find({ wanted => \&ProcessFile, no_chdir => 1 }, '.');

exit 0;

sub ProcessDir
{
	return unless( -d $_ );
	my $lcname = lc($_);
	return if ($_ eq $lcname);
	return if ( -e $lcname );
	print STDERR "MKDIR: $lcname\n";
	mkpath $lcname, 0, 0777;
}

sub ProcessFile
{
	if ( -l $_ )
	{
		# clean up stale links
		my $path = readlink( $_ );
		unless ( -e $path )
		{
			print STDERR "STALE: $_ => $path\n";
			unlink( $_ );
		}
	}
	elsif ( -f $_ )
	{
		my $filename = basename( $_ );
		$_ = abs_path($_);
		my $lcname = lc($_);

		if ( $_ ne $lcname )
		{
			# if the link is stale or non-existent
			my $path = -l $lcname ? readlink( $lcname ) : "";
			if ( $_ ne $path )
			{
				# link to lowercase name
				print STDERR "LINK: $_ => $lcname\n";
				unlink( $lcname );
				symlink( $_, $lcname );
			}
		}
	}
}

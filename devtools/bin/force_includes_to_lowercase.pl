#!/usr/bin/perl -w
use File::Find;
use strict;

find({ wanted => \&ProcessFile, no_chdir => 1 }, '.');

sub ProcessFile
{
	my $file = $_;
	if (-f $_ && ! -l $_)
	{
		system( 'p4', 'edit', $file );

        	my $new_file = "$file.$$";
	        open(my $fh, "<", $file);
       		open(my $new_fh, ">", $new_file);
       	 	while(my $line = <$fh>)
       	 	{
       	        	if ($line =~ /#\s*include\s+([<"].*[>"])/)
       	        	{
                        	my $include = $1;
                        	my $new_include = lc $include;
				$new_include =~ tr|\\|/|; # fix back slashes
				$line =~ s/\Q$include\E/$new_include/;
			}
			print $new_fh $line;
       		}
       		rename $new_file, $file;
		close $new_fh;

		# revert file if unchanged
		system( 'p4', 'revert', '-a', $file );
	}
}

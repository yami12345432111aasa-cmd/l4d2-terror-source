#!/usr/bin/perl -w
use FindBin;
use strict;

my $sleep = 30*60;
while(1)
{
	my $start = time;
	print scalar(localtime($start)), " Autobuilding...\n";
	system("$FindBin::Bin/autobuilder2.pl", '-onlyifnew', @ARGV);
	my $stop = time;
	print scalar(localtime($stop)), " Sleeping...\n";
	my $duration = $stop - $start;
	my $wait = $sleep - $duration;
	sleep($wait) if ($wait > 0)
}

#!/usr/bin/perl

use strict;
use Encode;

if( scalar( @ARGV ) < 2 )
{
   die("Usage:  firstfile secondfile outfile");
}

sub loadlanguagefile
{
   my $filename = @_[0];
   
   # read file
   open(my $in, '<:raw', $filename) || die("Could not open $filename!\n");
   my $text = do { local $/; <$in> };
   close $in;
   
   # now decode to use character semantics (no need to specify LE or BE when reading)
   my $content = decode('UTF-16LE', $text);
   my @data = split /\n/, $content;
   
   my %tokenlist;

   # parse first into components
   foreach( @data )
   {
      chomp;
      my @line = ($_ =~ /(".*?"|\S+)/g);
      next if scalar( @line ) < 2;
      next if substr($line[0], 0, 1) eq '/';
      next if substr($line[0], 0, 1) ne '"';
      next if $line[0] =~ m/\[english\]/;
   
      $tokenlist{ $line[0] } = $line[1];
#      print $line[0]."->".$line[1]."\n";
   }

   return %tokenlist;
}

my %firstdata = loadlanguagefile( $ARGV[0] );
my %seconddata = loadlanguagefile( $ARGV[1] );
my %deletedata;

# remove all keys that exist, resulting in the list of keys we need to remove
foreach my $key (keys %seconddata)                      
{
   # special Holdout->Survival hack
   my $k = $key;
   $key =~ s/HoldoutCoop/Survival/;
   $key =~ s/Holdout/Survival/;
   next if exists( $firstdata{ $key } );
   $deletedata{ $key } = $seconddata{ $key };
}

#foreach my $key (keys %deletedata)
#{
#   print $key . "\n";
#}
#exit;

# read second again, then output it back out with missing keys removed

# read file
open(my $in, '<:raw', $ARGV[1] ) || die("Could not open $ARGV[1]!\n");
my $text = do { local $/; <$in> };
close $in;

# now decode to use character semantics (no need to specify LE or BE when reading)
my $content = decode('UTF-16', $text);
my @data = split /\n/, $content;

my @out;

foreach( @data )
{
   # special Holdout->Survival hack
   $_ =~ s/HoldoutCoop/Survival/;
   $_ =~ s/Holdout/Survival/;

   my @line = ($_ =~ /(".*?"|\S+)/g);
   if( scalar( @line ) > 1 )
   {
      next if exists( $deletedata{ $line[0] } );
      # check [english] inserts too
      my $e = $line[0];
      $e =~ s/\[english\]//;
      next if exists( $deletedata{ $e } );
   }

   push( @out, $_ );
#   print $_ . "\n"
}

#write file
my $output_str = join "\n", @out;

open my $out, '>:raw', $ARGV[2];
print $out "\xff\xfe"; #we have to manually put the BOM
print $out encode("UTF-16LE", $output_str);
close $out;



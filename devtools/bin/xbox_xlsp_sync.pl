#!c:\perl\bin\perl.exe -w

use CGI;
use P4Run;
use Data::Dumper;
use strict;
use warnings;
use diagnostics;
use vars qw(%CFG);

# Temp fix until fileserver gets rebooted.
local $ENV{'PATH'} = 'C:\Perl\site\bin;C:\Perl\bin;C:\Program Files\Perforce;' . $ENV{'PATH'};

local %CFG = (
	'Left4Dead' => {
		image_dir => 'e:/user/xbox/xbox_l4d',
		request_counter => 'l4d_xlsp_sync_to',
		status_counter => 'l4d_xlsp_synced_at',
	},
	'Left4Dead2' => {
		image_dir => 'e:/user/xbox/xbox_l4d2',
		request_counter => 'l4d2_xlsp_sync_to',
		status_counter => 'l4d2_xlsp_synced_at',
	},
	'Left4Dead2 TU0' => {
		image_dir => 'e:/user/xbox/xbox_l4d2_rel',
		request_counter => 'l4d2_xlsp_sync_to',
		status_counter => 'l4d2_xlsp_synced_at',
	},
	'Left4Dead2 Demo' => {
		image_dir => 'e:/user/xbox/xbox_l4d2_demo',
		request_counter => 'l4d2_demo_xlsp_sync_to',
		status_counter => 'l4d2_demo_xlsp_synced_at',
	},

);


P4Run::SetUser('script');


my $q = new CGI;

my $mod = $q->param('mod') || 'Left4Dead2 TU0';
my $change = $q->param('customchange') || $q->param('change') || 0;
my $cfg = $CFG{$mod};


if ($change)
{
	my $result = P4Run('counter', $cfg->{request_counter}, $change) if $change && $change =~ /^\d+$/;
	print $q->redirect("https://fileserver.valvesoftware.com/cgi-bin/xbox_xlsp_sync.pl?mod=$mod");
}
else
{
	my @dirs = ScanDir($cfg->{image_dir});
	my ($requested) = P4Run('counter', $cfg->{request_counter});
	my ($current) = P4Run('counter', $cfg->{status_counter});

	DisplayPage($q, $mod, $requested->{value}, $current->{value}, \@dirs);

}

exit(0);

sub ScanDir
{
	my $dir = shift;

	return () unless opendir(my $dirh, $dir);
	my @dirs = sort {
		-C "$dir/$a" <=> -C "$dir/$b"
	} grep {
		/^DVD_\d+_\d+_\d+_\d+_\d+_[AP]M$/ && -d "$dir/$_"
	} readdir( $dirh );

	splice(@dirs, 20);
	my @entries = map {
		{
			build => $_,
			isXLSPBuild => isXLSPServerBuild("$dir/$_"),
			change => getBuildChangeList("$dir/$_"),
		}
	} grep {
		isFinished("$dir/$_")
	} @dirs;

	return @entries;
}

sub isXLSPServerBuild
{
	my $dir = shift;

	open( my $fh, "$dir/notes.txt" ) || return 0;
	my $line = <$fh>;
	return 1 if ($line && $line =~ /XLSP Dedicated Server Build/);

	return 0;
}

sub isFinished
{
	my $dir = shift;

	open( my $fh, "$dir/dvdlog.txt" ) || return 0;
	while(my $line = <$fh>)
	{
		return 1 if ($line =~ /\*\*\* FINISHED \*\*\*/);
	}
	return 0;
}


sub getBuildChangeList
{
	my $dir = shift;
	open(my $fh, "$dir/version.txt") || return -1;
	my $line = <$fh>;
	my ($changelist) = ($line =~ /Change (\d+)/);

	return $changelist || -1;
}

sub DisplayPage
{
	my $q = shift;
	my $mod = shift;
	my $requested = shift || 0;
	my $current = shift || 0;
	my $entries = shift;

	print $q->header;
	print $q->start_html(
		-title=>"$mod: req: requested current: $current",
		-style=>{'src'=>'/css/toolpage.css'}
	);

	print '<div id="content">';
	print $q->h1(" Xbox XLSP Sync");

	print '<div id="wrapper">';
	print $q->h2("$mod &raquo; <small>Requested: $requested, Current: $current</small>");

	print $q->p;
	if ($requested == $current) {
		print "The server is synced with the requested change list. Any change in the requested change list will cause the server to restart.<br/>";
	} else {
		print "The server is not yet synced to the requested change list. Please wait a couple of minutes for this to complete. An email will be sent to XLSPUpdateList\@valvesoftware.com upon completion<br/>";
	}

	print $q->p;
	print "Selecting a non-XLSP flagged build may cause instability. Please choose carefully!<br/>";

	print $q->start_form(-name=>'syncform',-method=>'GET', -action=>$q->self_url);

	print $q->start_table({-border=>0});
	print $q->Tr($q->th('&nbsp;'), $q->th("Mod"), $q->th("Changelist"), $q->th('&nbsp;'));

	print $q->Tr(
		$q->td('&nbsp;'),
		$q->td( $q->popup_menu(-name=>'mod', -values => [ sort keys %CFG ],-default=>$mod,-onchange=>'document.syncform.submit.click();') ),
		$q->td( $q->textfield('customchange'),"&nbsp;" ),
		$q->td( $q->submit('submit', 'Sync Changelist') ),
	);
	print $q->end_table;

	print $q->h2("Images");
	print $q->start_table({-border=>0});
	print $q->Tr($q->th("Image"), $q->th("Change"), $q->th("Flags"), $q->th('Sync'));
	for my $entry (@$entries)
	{
		my $flags = "&nbsp;";
		$flags .= ' [XLSP]' if $entry->{isXLSPBuild};
		$flags .= ' [RQST]' if $entry->{change} == $requested;
		$flags .= ' [CURR]' if $entry->{change} == $current;
		print $q->Tr($q->td($entry->{build}), $q->td($entry->{change}), $q->td($flags), $q->td("<input type=\"radio\" name=\"change\" value=\"$entry->{change}\">"));
	}

	print $q->end_table;
	print $q->p;
	print $q->endform;

	print '</div></div>';

	print $q->end_html;
}

sub PrintHeader
{
	my $q = shift;
	my $requested = shift;
	my $current = shift;


}

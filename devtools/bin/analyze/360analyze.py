"""Tools to wrap the xdk minidump analyzer"""

import os, sys, subprocess, re, dateutil.parser, time, optparse
from fnmatch import fnmatch
from datetime import datetime
from getpass import getuser

# this will store the path to the analyzer exe
g_AnalyzerExe = None 

def GetAnalyzerExe():
    """Find the path to the minidump analyzer tool from microsoft.
     Return None if not found."""

    # right now, make this assumption
    exe = r"C:\Program Files\Microsoft Xbox 360 SDK\bin\win32\i386kd.exe"
    if ( os.path.exists(exe) ):
        return exe
    else:
        return None

def GetAnalyzerScript():
    txt = "360analyze.txt"
    if ( os.path.exists(txt) ):
        return txt
    else:
        return None

def ProcessDump( dumpfilenm ) :
    """ Crack a .dmp file and return the output from the analyzer tool """
    tooloutput = None
    
    args = "-lines -cf %s -z %s" %  (  g_AnalyzerTxt, dumpfilenm )
    cmdline = '"%s" %s' % (g_AnalyzerExe, args)
    print cmdline
    pipe = subprocess.Popen( cmdline,
                            shell=True,
                            bufsize=1024*1024,
                            stdout=subprocess.PIPE).stdout

    return pipe.read()

    #end fn

def MkLogFileName( dumpfilenm ):
    """For a dump file, return a corresponding logfile name
    as a tuple (directory, filename) """
    root, fl = os.path.split( os.path.abspath(dumpfilenm) )
    return (root, fl + ".txt" )

def FindDateInAnalysis( analysis ):
    """Given a crash dump output, try to find the actual timestamp
    of the crash. Return a datetime of possible, None otherwise"""
    finder = re.compile( r"Debug session time:\s+([^\r\n]*?)$", re.MULTILINE )
    result = finder.search(analysis)
    if result:
        datestring = result.group(1)
        return dateutil.parser.parse(datestring,fuzzy=True)
    else:
        return None

def ProcessAllIn( directory, reprocess = False, dateafter = None ) :
    """Crack all the dumps in the directory and return a tuple:
    ( big string containing all their analyses,
      datetime of earliest processed dump,
      datetime of last processed dump )
      
    If reprocess is true, will re-crack even already cracked dumps.
    dateafter (optional) can contain a datetime object; if present,
     dumps with a creation time before it will not be considered.
     """
    retval = []
    date_earliest = None
    date_latest = None
    for root, dirs, files in os.walk(directory) :
        # for all dmp files
        for name in [x for x in files if fnmatch(x, "*.dmp")]:
            # full path to the dump
            dumpath =  os.path.join(root,name)

            # does it meet the date filter (if present)?
            if dateafter:
                if ( datetime.fromtimestamp(os.stat(dumpath).st_ctime) <
                     dateafter ):
                    continue
                
            
            # the name for the report
            reportname = os.path.join( *MkLogFileName(dumpath) )
            # print reportname
            # if we've already done this one, skip it
            if ( (not reprocess) and
                 os.path.exists( reportname ) ) :
                 continue

            sys.stderr.write("Analyzing " + dumpath + "\n")
            analysis = ProcessDump( dumpath )
            reportfile = file(reportname,"w")
            reportfile.write(analysis)
            reportfile.close()

            # if we can find the date when the dump was
            # made (as opposed to the timestamp of when
            # it was copied), touch the report file to
            # that date.
            analysis_date = FindDateInAnalysis(analysis)
            if analysis_date :
                tstamp = time.mktime(analysis_date.timetuple())
                os.utime(reportname, (tstamp, tstamp))
                if ( ( not date_earliest ) or
                     ( analysis_date < date_earliest ) ) :
                    date_earliest = analysis_date
                    
                if ( ( not date_latest ) or
                     ( analysis_date > date_latest ) ) :
                    date_latest = analysis_date
                

            retval.append("\n-------------\n")
            retval.append(dumpath)
            retval.append("\n-------------\n")
            retval.append(analysis)
            retval.append("\n\n")

    return ( "".join(retval), date_earliest, date_latest )
    
    
def Initialize() :
    """Setup."""
    global g_AnalyzerExe, g_AnalyzerTxt

    g_AnalyzerExe = GetAnalyzerExe()
    g_AnalyzerTxt = GetAnalyzerScript()
    if ( not g_AnalyzerExe ) :
        print "Could not find minidump analyzer at %s" % r"C:\Program Files\Microsoft Xbox 360 SDK\bin\win32\i386kd.exe"
        sys.exit(1)

    if ( not g_AnalyzerTxt ):
         print "Could not find analyze.txt"
         sys.exit(1)


def GetEmailOptions( opts ) :
    """Given the contents of an optparser below, extract information to
    be used for emailing the dump output.
    Return tuple: (to address, from address, subject)"""
    if ( not opts.emailto ):
        return None

    emailto = opts.emailto

    if opts.emailfrom :
        emailfrom = opts.emailfrom
    else:
        emailfrom = "%s@valvesoftware.com" % getuser()

    if opts.emailsubj :
        emailsubj = opts.emailsubj
    else:
        emailsubj = None
    
    return ( emailto, emailfrom, emailsubj )
# end GetEmailOptions

def SendEmailReport( emailopts, text ):
    """Send an email to the specified address. 
    emailopts is a tuple: ( to address, from address, subject line )
    text is the body of the message """
    # make a temporary file
    import tempfile
    fd, fname = tempfile.mkstemp( text=True )
    os.close(fd)
    if True :
        fyle = open( fname, "w+" )
        fyle.write( text )
        fyle.close()
        os.system( "smtpmail -from %s -to %s -subject %s "
                   "-server %s  %s" %
                   ( emailopts[1], emailopts[0], emailopts[2],
                     "exchange.valvesoftware.com", fname ) )
    if True :
        os.remove( fname ) 
    

# end SendEmailReport

g_optparser = optparse.OptionParser(usage="Usage: 360analyze.py [options] <dirname>")
g_optparser.add_option("-d", "--dateafter", dest="dateafter", type="string",
                       metavar="DATE",
                       help="Only process dumps that have a creation date after this.")

g_optparser.add_option("-f", "--force", dest="forcereparse", action="store_true",
                       default = False,
                       help="Reprocess dumps that have been processed before.")

g_optparser.add_option("-u", "--user", dest="emailfrom", action="store",
                       default = None,
                       help="Specify 'from' line in email report (optional)")

g_optparser.add_option("-e", "--email", dest="emailto", action="store",
                       default = None,
                       help="Send an email containing all dump reports to this address (optional)")

g_optparser.add_option("-s", "--subject", dest="emailsubj", action="store",
                       default = None,
                       help="If sending an email, make this the subject line." )


def main(argv) : 
    Initialize()
    (opts, args) = g_optparser.parse_args(argv[1:])
    if (len(args) < 1):
        g_optparser.print_help()
        sys.exit(0)

    # see if option has been passed to only parse dumps
    # created after a certain date
    if opts.dateafter:
        date = dateutil.parser.parse(opts.dateafter,fuzzy=True)
    else:
        date = None

    emailoptions = GetEmailOptions( opts )

    analysisoutput = ProcessAllIn( args[0], dateafter=date, reprocess=opts.forcereparse )

    if emailoptions :
        subj = emailoptions[2]
        if ( ( not subj )      and
             analysisoutput[1] and
             analysisoutput[2] ) :
            # if subject not specified, make one from the dates
            fmt = "%m/%d %H:%M"
            subj = "\"360 crashes %s to %s\"" % (
                analysisoutput[1].strftime( fmt ),
                analysisoutput[2].strftime( fmt ) )
            
        SendEmailReport( (emailoptions[0], emailoptions[1], subj),
                         analysisoutput[0] ) 
    
    print analysisoutput[0]

        

if __name__ == "__main__" :
    main(sys.argv)

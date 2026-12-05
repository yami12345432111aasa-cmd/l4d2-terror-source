#
# (Fairly rough) Script to load .project files and create vs2010 file for WinGDB remote 
# debugging of Linux l4d2
#

#
# Imports
#

import sys
import os, fnmatch 
import uuid

# Run vpc

os.system("devtools\\bin\\vpc /f /linux32 /mksln l4d2.mak +port /left4dead2")

# Parameters

mainMak = "l4d2.mak"								# Main makefile
slnName  = "l4d2_linux.sln"							# Name of solution
root_linux = "/home/paul/p4/"						# Root dir of p4 on linux
root_win = "L:\\"									# Root dir of p4 pn windows

BUILD		= 'distcc-pump make -f l4d2.mak CC=&quot;distcc gcc&quot; CXX=&quot;distcc g++&quot; MAKE_JOBS=22 VALVE_NO_AUTO_P4=1'
CLEAN		= 'make -f l4d2.mak clean VALVE_NO_AUTO_P4=1'
REBUILD		= CLEAN + ";" + BUILD
DEPLOY		= 'null.bat'
BUILDDIR	= '/home/paul/p4/console/l4d2/src'
GAMEDIR		= '/home/paul/p4/console/l4d2/game'
ARGS		= '-game left4dead2 -sw -dev -w 1280 -h 1024 +map c1m2_streets -nomousegrab'
ENVVARS		= 'DISPLAY=192.168.1.10:0.0;LD_LIBRARY_PATH=/home/paul/p4/console/l4d2/game/bin;LD_PRELOAD=/lib/i386-linux-gnu/libpthread.so.0'
GAMEEXE		= 'hl2_linux'
ADDLIBDIR	= '/home/paul/p4/console/l4d2/game/bin'
USER		= 'paul'
PASS		= 'putyourpasswordhere'
IPADDR		= '192.168.1.10'

# derived from params

root_win_drive = root_win[0]
root_win2 = root_win.replace("\\","/")
root_win3 = "/cygdrive/" + root_win_drive + "/"

#
# Proc to replace all 'xxxSTRxxx' with STR in a string
#

def replacevars(str):
	str = str.replace("xxxBUILDxxx", BUILD)
	str = str.replace("xxxCLEANxxx", CLEAN)
	str = str.replace("xxxREBUILDxxx", REBUILD)
	str = str.replace("xxxDEPLOYxxx", DEPLOY	)
	str = str.replace("xxxBUILDDIRxxx", BUILDDIR)
	str = str.replace("xxxGAMEDIRxxx", GAMEDIR)
	str = str.replace("xxxARGSxxx", ARGS)
	str = str.replace("xxxENVVARSxxx", ENVVARS)
	str = str.replace("xxxGAMEEXExxx", GAMEEXE)
	str = str.replace("xxxADDLIBDIRxxx", ADDLIBDIR)
	str = str.replace("xxxUSERxxx", USER)
	str = str.replace("xxxPASSxxx", PASS)
	str = str.replace("xxxIPADDRxxx", IPADDR)
	return str

#
# These lines are LONG. Exporting wgdb settings and search for values to change things here that are not parameterised
#

STR_BUILDWGDB = '<ProjectExtensions><VisualStudio><UserProperties WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteBuildCommand="xxxBUILDxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteRebuildCommand="xxxREBUILDxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteCleanCommand="xxxCLEANxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteDeployCommand="xxxDEPLOYxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathRemoteBuildDirectory="xxxBUILDDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteBuildVariables="BUILD_CONFIGURATION=&quot;release&quot;" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDeployBeforeStartDebugging="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDeployOnlyIfFileChanged="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathWorkingDirectory="xxxGAMEDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strLaunchArguments="xxxARGSxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strLaunchEnvironment="xxxENVVARSxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_bStopInMain="true" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathExecutable="xxxGAMEDIRxxx/xxxGAMEEXExxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSharedLibraryDirectories="xxxADDLIBDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_bSourceSession="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDisableHangReporter="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDebugger="gdb" WinGDB_TWdaRyclTWdkYdOXLdSygg_bReuseStandardBuildCommand="true" WinGDB_TWdaRyclTWdkYdOXLdSygg_strDebugHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_TWdaRyclTWdkYdOXLdSygg_strBuildHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_TWdaRyclTWdkYdOXLdSygg_selBuildBeforeStartDebugging="2" WinGDB_TWdaRyclTWdkYdOXLdSygg_selDeployAction="1" WinGDB_TWdaRyclTWdkYdOXLdSygg_selByteOrder="1" WinGDB_TWdaRyclTWdkYdOXLdSygg_selTargetType="0" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteBuildCommand="xxxBUILDxxx CFG=&quot;debug&quot;" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteRebuildCommand="xxxREBUILDxxx CFG=&quot;debug&quot;" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteCleanCommand="xxxCLEANxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteDeployCommand="xxxDEPLOYxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathRemoteBuildDirectory="xxxBUILDDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteBuildVariables="BUILD_CONFIGURATION=&quot;debug&quot;" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDeployBeforeStartDebugging="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDeployOnlyIfFileChanged="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathWorkingDirectory="xxxGAMEDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strLaunchArguments="xxxARGSxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strLaunchEnvironment="xxxENVVARSxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_bStopInMain="true" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathExecutable="xxxGAMEDIRxxx/xxxGAMEEXExxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathSharedLibraryDirectories="xxxADDLIBDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_bSourceSession="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDisableHangReporter="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathDebugger="gdb" WinGDB_qVB57QUOT0lynJh0o1aKEg_bReuseStandardBuildCommand="true" WinGDB_qVB57QUOT0lynJh0o1aKEg_strDebugHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_qVB57QUOT0lynJh0o1aKEg_strBuildHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileCompilerC="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileCompilerCXX="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileAR="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileRM="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileMKDIR="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileIntDir="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileDestDir="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileCFLAGS="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileCXXFLAGS="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strMakefileLDFLAGS="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDeployFile="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDeployTargetDirectory="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteSolutionBuildCommand="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteSolutionRebuildCommand="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteSolutionCleanCommand="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteSolutionDeployCommand="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathRemoteSolutionBuildDirectory="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteSolutionBuildVariables="" WinGDB_TWdaRyclTWdkYdOXLdSygg_bSolutionDeployOnlyIfFileChanged="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSolutionDeployFile="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSolutionDeployTargetDirectory="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathCore="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strTarget="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathLoadProgramPath="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathExecutableOnTarget="" WinGDB_TWdaRyclTWdkYdOXLdSygg_bServerAutoLaunch="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_bUseSysroot="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDynamicLinker="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathServerLibraryPaths="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathServerPath="" WinGDB_TWdaRyclTWdkYdOXLdSygg_bServerPortIsForwarded="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathCustomPreLoadInitScript="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathCustomInitScript="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathCustomCondPreLoadInitScript="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathCondCustomInitScript="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strAdditionalDebuggerOptions="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSourceDirectories="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDebugInfoDirectory="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSysrootOnHost="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSysrootOnTarget="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strVisualizerProfile="" WinGDB_TWdaRyclTWdkYdOXLdSygg_bUseProtoCtl="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathProtoCtlLogFile="" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathToolchain="" WinGDB_TWdaRyclTWdkYdOXLdSygg_strDebugTargetLogin="" WinGDB_3EwU3h6Qpy7kip8pmzYvdg_strProjectStateSignals="" WinGDB_qVB57QUOT0lynJh0o1aKEg_selBuildBeforeStartDebugging="2" WinGDB_qVB57QUOT0lynJh0o1aKEg_selDeployAction="1" WinGDB_qVB57QUOT0lynJh0o1aKEg_selByteOrder="1" WinGDB_qVB57QUOT0lynJh0o1aKEg_selTargetType="0" /></VisualStudio></ProjectExtensions>'
STR_SKIPWGDB = '<ProjectExtensions><VisualStudio><UserProperties WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteBuildCommand="null.bat" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteRebuildCommand="null.bat" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteCleanCommand="null.bat" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteDeployCommand="null.bat" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathRemoteBuildDirectory="xxxBUILDDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strRemoteBuildVariables="BUILD_CONFIGURATION=&quot;release&quot;" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDeployBeforeStartDebugging="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDeployOnlyIfFileChanged="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathWorkingDirectory="xxxGAMEDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strLaunchArguments="xxxARGSxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_strLaunchEnvironment="xxxENVVARSxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_bStopInMain="true" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathExecutable="xxxGAMEDIRxxx/xxxGAMEEXExxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathSharedLibraryDirectories="xxxADDLIBDIRxxx" WinGDB_TWdaRyclTWdkYdOXLdSygg_bSourceSession="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_bDisableHangReporter="false" WinGDB_TWdaRyclTWdkYdOXLdSygg_pathDebugger="gdb" WinGDB_TWdaRyclTWdkYdOXLdSygg_bReuseStandardBuildCommand="true" WinGDB_TWdaRyclTWdkYdOXLdSygg_strDebugHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_TWdaRyclTWdkYdOXLdSygg_strBuildHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_TWdaRyclTWdkYdOXLdSygg_selBuildBeforeStartDebugging="2" WinGDB_TWdaRyclTWdkYdOXLdSygg_selDeployAction="1" WinGDB_TWdaRyclTWdkYdOXLdSygg_selByteOrder="1" WinGDB_TWdaRyclTWdkYdOXLdSygg_selTargetType="2" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteBuildCommand="null.bat" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteRebuildCommand="null.bat" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteCleanCommand="null.bat" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteDeployCommand="null.bat" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathRemoteBuildDirectory="xxxBUILDDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strRemoteBuildVariables="BUILD_CONFIGURATION=&quot;debug&quot;" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDeployBeforeStartDebugging="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDeployOnlyIfFileChanged="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathWorkingDirectory="xxxGAMEDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strLaunchArguments="xxxARGSxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_strLaunchEnvironment="xxxENVVARSxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_bStopInMain="true" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathExecutable="xxxGAMEDIRxxx/xxxGAMEEXExxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathSharedLibraryDirectories="xxxADDLIBDIRxxx" WinGDB_qVB57QUOT0lynJh0o1aKEg_bSourceSession="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_bDisableHangReporter="false" WinGDB_qVB57QUOT0lynJh0o1aKEg_pathDebugger="gdb" WinGDB_qVB57QUOT0lynJh0o1aKEg_bReuseStandardBuildCommand="true" WinGDB_qVB57QUOT0lynJh0o1aKEg_strDebugHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_qVB57QUOT0lynJh0o1aKEg_strBuildHostLogin="xxxUSERxxx:xxxPASSxxx@xxxIPADDRxxx:22" WinGDB_qVB57QUOT0lynJh0o1aKEg_selBuildBeforeStartDebugging="2" WinGDB_qVB57QUOT0lynJh0o1aKEg_selDeployAction="1" WinGDB_qVB57QUOT0lynJh0o1aKEg_selByteOrder="1" WinGDB_qVB57QUOT0lynJh0o1aKEg_selTargetType="2" /></VisualStudio></ProjectExtensions>'

#
# Data
#

projFiles = []
projDict = {}
vcprojNames = {}
vcprojPaths = {}
makPaths = {}
vcprojFilterPaths = {}
vcprojGUIDs = {}
slnGUID = uuid.uuid1()
sourceGUID = uuid.uuid1()
headerGUID = uuid.uuid1()
otherGUID = uuid.uuid1()

#
# Let's get a list of all the .project codelight files we are interested in (slightly easier to parse than vpc files)
#

makFile = open(mainMak)
makeLines = makFile.readlines()
makFile.close()

# loop over lines and grab makefile paths

for line in makeLines :
	part = line.split()
	if len(part) > 5 : 
		if ((root_win_drive in part[1]) and part[5].endswith(".mak")):
			str = (part[1]+"/"+part[5][:-3]+"project").replace(root_win3, root_win).replace("/","\\")
			projFiles.append(str)

if (len(projFiles) == 0):
	print("Nothing to convert\n")
	exit(1)

#
# Generate the solution
#

# Open file and write header

slnFile = open(slnName, "w")
slnFile.write("Microsoft Visual Studio Solution File, Format Version 11.00\n")
slnFile.write("# Visual Studio 2010\n")

# Add the projects

wgdbGUID = uuid.uuid1()

for file in projFiles:

	# Project GUID
	vcprojGUIDs[file] = uuid.uuid1()

	# VC Project names
	vcprojNames[file] = os.path.basename(file).split(".")[0][:-8]  # -8 strips _linux32
	vcprojPaths[file] = file.split(".")[0] + ".vcxproj"
	makPaths[file] = file.split(".")[0] + ".mak"
	vcprojFilterPaths[file] = vcprojPaths[file] + ".filters"

	# Write two lines per project

	slnFile.write('Project("{%s}") = "%s", "%s", "{%s}"\n' % (slnGUID, vcprojNames[file], vcprojPaths[file], vcprojGUIDs[file]))
	slnFile.write("EndProject\n")

slnFile.write('Project("{%s}") = "%s", "%s", "{%s}"\n' % (slnGUID, "wgdb.vcxproj", "wgdb\\wgdb.vcxproj", wgdbGUID))
slnFile.write("EndProject\n")


# Now write out configurations (all non-build apart from wgdb)

slnFile.write('Global\n')

slnFile.write('GlobalSection(SolutionConfigurationPlatforms) = preSolution'	+ '\n')
slnFile.write('Debug|Win32 = Debug|Win32'									+ '\n')
slnFile.write('Release|Win32 = Release|Win32'								+ '\n')
slnFile.write('EndGlobalSection'											+ '\n')
slnFile.write('GlobalSection(ProjectConfigurationPlatforms) = postSolution'	+ '\n')

# loop and put in the configs

for file in projFiles:
	slnFile.write('{%s}.Debug|Win32.ActiveCfg = Debug|Win32\n' % vcprojGUIDs[file])
	slnFile.write('{%s}.Release|Win32.ActiveCfg = Release|Win32\n' % vcprojGUIDs[file])
	slnFile.write('{%s}.Debug|Win32.Build.0 = Debug|Win32\n' % vcprojGUIDs[file])
	slnFile.write('{%s}.Release|Win32.Build.0 = Release|Win32\n' % vcprojGUIDs[file])

slnFile.write('{%s}.Debug|Win32.ActiveCfg = Debug|Win32\n' % wgdbGUID)
slnFile.write('{%s}.Release|Win32.ActiveCfg = Release|Win32\n' % wgdbGUID)
slnFile.write('{%s}.Debug|Win32.Build.0 = Debug|Win32\n' % wgdbGUID)
slnFile.write('{%s}.Release|Win32.Build.0 = Release|Win32\n' % wgdbGUID)

slnFile.write('EndGlobalSection'											+ '\n')
slnFile.write('GlobalSection(SolutionProperties) = preSolution'				+ '\n')
slnFile.write('HideSolutionNode = FALSE'									+ '\n')
slnFile.write('EndGlobalSection'											+ '\n')

slnFile.write('EndGlobal\n')
	
slnFile.close()

#
# Project files
#

#
# wgdb dir and project
#

if not os.path.exists("wgdb"): 
	os.makedirs("wgdb") 
	
projFiles.append("wgdb")
vcprojNames["wgdb"] = "wgdb"
vcprojPaths["wgdb"] = "wgdb\wgdb.vcxproj"
vcprojFilterPaths["wgdb"] = vcprojPaths["wgdb"] + ".filters"


for file in projFiles:

	# Storage for the filenames in each project

	projDict[file] = [[],[],[],]
	sourceList = projDict[file][0]
	headerList = projDict[file][1]
	otherList = projDict[file][2]

	if file != "wgdb":
	
		# Project GUID

		vcprojGUIDs[file] = uuid.uuid1()
	
		# read the filenames

		projectfile = open(file)
		lines = projectfile.readlines()
		projectfile.close()

		#
		# Loop to get the project files (source, include and other)
		#
	
		for line in lines:

			# Determine what type of file

			if ("VirtualDirectory" in line and "Source Files" in line):
				filelist = sourceList
			elif ("VirtualDirectory" and "Header Files" in line):
				filelist = headerList
			elif ("VirtualDirectory" in line):
				filelist = otherList

			# Extract file names and add to list

			if ("<File Name=" in line):	
				parts = line.split("\"")
				if (len(parts) == 3):
					filelist.append(parts[1])

		#
		# Add makefile
		#

		otherList.append(makPaths[file])

	else:
		vcprojGUIDs[file] = wgdbGUID
		otherList.append("..\\" + mainMak)
		otherList.append("..\\" +  "devtools\makefile_base_posix.mak")

	#
	# Output Project
	#

	vcprojFile = open(vcprojPaths[file], "w")

	# header

	vcprojFile.write('<?xml version="1.0" encoding="utf-8"?>\n')
	vcprojFile.write('<Project DefaultTargets="Build" ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">\n')
	vcprojFile.write('<ItemGroup Label="ProjectConfigurations">\n')
	vcprojFile.write('<ProjectConfiguration Include="Release|Win32">\n')
	vcprojFile.write('<Configuration>Release</Configuration>\n')
	vcprojFile.write('<Platform>Win32</Platform>\n')
	vcprojFile.write('</ProjectConfiguration>\n')
	vcprojFile.write('<ProjectConfiguration Include="Debug|Win32">\n')
	vcprojFile.write('<Configuration>Debug</Configuration>\n')
	vcprojFile.write('<Platform>Win32</Platform>\n')
	vcprojFile.write('</ProjectConfiguration>\n')
	vcprojFile.write('</ItemGroup>\n')

	# files

	vcprojFile.write('<ItemGroup>\n')
	for fname in sourceList:
		vcprojFile.write('<ClCompile Include="%s"/>\n' % fname)
	vcprojFile.write('</ItemGroup>\n')

	vcprojFile.write('<ItemGroup>\n')
	for fname in headerList:
		vcprojFile.write('<ClInclude Include="%s"/>\n' % fname)
	vcprojFile.write('</ItemGroup>\n')

	vcprojFile.write('<ItemGroup>\n')
	for fname in otherList:
		vcprojFile.write('<None Include="%s"/>\n' % fname)
	vcprojFile.write('</ItemGroup>\n')

	# footer

	vcprojFile.write('<PropertyGroup Label="Globals">\n')
	vcprojFile.write('<ProjectGuid>{%s}</ProjectGuid>\n' % vcprojGUIDs[file])
	vcprojFile.write('<ProjectName>%s</ProjectName>\n' % vcprojNames[file])
	vcprojFile.write('<Keyword>MakeFileProj</Keyword>\n')
	vcprojFile.write('</PropertyGroup>\n')

	# WinGDB extensions

	if (file != "wgdb"):
		str = STR_SKIPWGDB
	else:
		str = STR_BUILDWGDB

	str = replacevars(str)

	vcprojFile.write(str+"\n")
	
	vcprojFile.write('</Project>\n')
	
	vcprojFile.close()

	#
	# Output filters
	#

	vcfilterFile = open(vcprojFilterPaths[file], "w")

	# header

	vcfilterFile.write('<?xml version="1.0" encoding="utf-8"?>\n')
	vcfilterFile.write('<Project DefaultTargets="Build" ToolsVersion="4.0" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">\n')

	vcfilterFile.write('<ItemGroup>\n')
	vcfilterFile.write('<Filter Include="Source Files"><UniqueIdentifier>{%s}</UniqueIdentifier></Filter>\n' % sourceGUID)
	vcfilterFile.write('<Filter Include="Header Files"><UniqueIdentifier>{%s}</UniqueIdentifier></Filter>\n' % headerGUID)
	vcfilterFile.write('<Filter Include="Build Files"><UniqueIdentifier>{%s}</UniqueIdentifier></Filter>\n' % otherGUID)
	vcfilterFile.write('</ItemGroup>\n')

	# files

	vcfilterFile.write('<ItemGroup>\n')
	for fname in sourceList:
		vcfilterFile.write('<ClCompile Include="%s"><Filter>Source Files</Filter></ClCompile>\n' % fname)
	vcfilterFile.write('</ItemGroup>\n')

	vcfilterFile.write('<ItemGroup>\n')
	for fname in headerList:
		vcfilterFile.write('<ClInclude Include="%s"><Filter>Header Files</Filter></ClInclude>\n' % fname)
	vcfilterFile.write('</ItemGroup>\n')

	vcfilterFile.write('<ItemGroup>\n')
	for fname in otherList:
		vcfilterFile.write('<None Include="%s"><Filter>Build Files</Filter></None>\n' % fname)
	vcfilterFile.write('</ItemGroup>\n')

	# footer
	
	vcfilterFile.write('</Project>\n')
	vcfilterFile.close()

	print "Generated %s\n" % vcprojPaths[file]

#
# Fixup mak files
#

makPaths[mainMak] = mainMak;

for key in makPaths:

	makFileName = makPaths[key]

	# Read

	makFile = open(makFileName)
	makeLines = makFile.readlines()
	makFile.close()

	# loop over lines and make the following replacements :

	idx = 0
	for line in makeLines :
		makeLines[idx] = line.replace(root_win, root_linux)
		makeLines[idx] = makeLines[idx].replace(root_win2, root_linux)
		makeLines[idx] = makeLines[idx].replace(root_win3, root_linux)		
		makeLines[idx] = makeLines[idx].replace("-D_POSIX=1 -D_LINUX=1", "-D_LINUX=1 -D_POSIX=1")
		makeLines[idx] = makeLines[idx].replace("-DPOSIX=1 -DLINUX=1", "-DLINUX=1 -DPOSIX=1")

		if root_linux in makeLines[idx]:
			makeLines[idx] = makeLines[idx].replace("\\", "/")

		idx = idx + 1

	# write out new file

	makFile = open(makFileName,"wb")	# wb to kill \r\n
	for line in makeLines : makFile.write(line)
	makFile.close()

print "\nFixed makefiles and Generated %s\n" % slnName

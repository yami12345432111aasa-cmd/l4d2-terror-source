// Copyright (c) 2008-, Valve LLC, All rights reserved. 
//
//  DRMClient.h
//
//	This file is to be imported by client applications that wish to link with our DRM library !
//
//


#ifndef _CEGCLIENT_H_
#define _CEGCLIENT_H_

#pragma once

//
//	This is the result code the DRM library passes to ExitProcess() when it terminates
//	a process that requires DRM processing.
//
#define	STEAM_PROCESS_TERMINATE_DRM_REQUIRED	0x8000DEAD

//
//	This function should be called exactly once by a client application.
//	The Steamworks_InitCEGLibrary() and Steamworks_TermCEGLibrary() will let steam know that a game was
//	running no matter what mechanism the user used to start the game.
//
extern	bool __cdecl Steamworks_InitCEGLibrary() ;

//
//	This function should be called exactly once by a client application, immediately 
//	before it is going to exit the game.
//
extern	bool __cdecl Steamworks_TermCEGLibrary() ;

//
//	This function checks to see whether an application has been 'stolen' - it does 
//	so by examining properties of the system on which we are running and checking if 
//	those properties match those expected through the encoding we've done into the binary !
//
extern bool	__cdecl Steamworks_TestSecret() ; 

//
//	This function checks to see whether an application has been 'stolen' - it does
//	so by examining the PE file (.dll or .exe) in which the DRM library has been linked
//	and determines whether the PE file has been modified.
//
extern bool __cdecl Steamworks_SelfCheck() ;

//
//	This function takes an interface pointer returned from a steam dll, and verifies 
//	that it actually references a legitimate steam client.
//
extern bool	__cdecl	Steamworks_ValidateComponentInterface(void** lpv) ; 



////////////////////////////////////////////////////
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//	this is only to be referenced indirectly through the CEG_Protect_Function macro !!
//
extern bool __cdecl	Steamworks_ProtectedFunctionCheck() ; 
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//
//	This is only referenced indirectly through the CEG_Protect_Virtual_Function macro !
//
extern bool __cdecl Steamworks_VirtualFunctionCheck() ; 
//
//	DO NOT DO NOT CALL THIS FUNCTION !
//
//	This symbol exists for the benefit of mingle.exe when it processes your .obj files
//	and should only appear in the initializers of a CEGProtectedFunction structure !
//
extern	void __cdecl Steamworks_InvalidReference() ; 


//
//	These handy macros help to generate unique variable names !
//
#define CEG_UNIQNAME2(x,y) x##y
#define CEG_UNIQNAME1(x,y) CEG_UNIQNAME2(x,y)
#define CEG_UNIQNAME(x) CEG_UNIQNAME1(x,__COUNTER__)
#define	CEG_STRING(z)	#z
#define	CEG_UNIQNAME3(x, y) CEG_STRING( x##y ) 

//
//	Too bad there's no hexadecimal 'G', F+1 will do
//
#define	CEG_PROTECT_SIGNATURE	0xCEF1CEF1
#define CEG_PROTECT_VIRTUAL_SIGNATURE	0xCEF10000

#define	CEG_SECTION_START_NAME	".ceg$a"
#define	CEG_SECTION_END_NAME	".ceg$x"
#define	CEG_SECTION_NAME		".ceg$m"
#define	CEG_THUNK_SECTION		".ceg$n"
#define	CEG_THUNK_STRINGS		".ceg$y"

//
//	This structure, when located in the CEG_SECTION_NAME section of an .obj file
//	instructs mingle on how to process the .obj file.
//	Mingle will modify customer .obj files to change the function pointers 
//	in m_PFNProtectedFuncion and m_PFNAssignedFunction.
//
struct	CEGProtectedFunction	{
	DWORD		m_Signature ;
	DWORD		m_cb ;	 
	void*		m_PFNProtectedFunction ; 
	void*		m_PFNAssignedFunction ; 
} ; 

#define	CEG_Protect_Function(x)	\
/* We use extern C so that CEG_UNIQNAME3 can generate the correct symbol in the pragma(comment)) step below */ \
extern "C" {	\
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_SECTION_NAME, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_SECTION_NAME) ensures this winds up with other similar symbols in the final image!*/ \
	extern __declspec(selectany)	__declspec(align(16)) __declspec(allocate(CEG_SECTION_NAME))	const	CEGProtectedFunction 	CEG_UNIQNAME1( CEGProtect_, x ) =	\
	{	\
		CEG_PROTECT_SIGNATURE,	\
		sizeof(CEGProtectedFunction),	\
		(x),	\
		Steamworks_ProtectedFunctionCheck,	\
	} ; \
	/* We have to force the linker to include this symbol in the image, in cast the target is linked with OPT:REF */ \
	__pragma( comment(linker, "/INCLUDE:" CEG_UNIQNAME3(_CEGProtect_, x) ) ) \
} 

#pragma pack(push, 1)
struct	CEG_Protection_Thunk {
	unsigned char	m_PushECXOpCode ; 
	unsigned char	m_MovEAXImmediate ; 
	void*			m_ProtectFunction ; 
	unsigned char	m_CallEAX ; 
	unsigned char	m_CallModRM ; 
	unsigned char	m_PopECXOpCode ; 
	unsigned char	m_JmpOpcode ;
	unsigned char	m_JmpEAXByte ; 
	unsigned char	m_Fill1 ; 
	void*			m_Specification ; 
};
#pragma pack(pop)

extern	void __cdecl CEG_ForceReference(const CEG_Protection_Thunk&, const char* ) ; 

#define	CEG_Protect_Virtual_Function3( name ) 	\
	__pragma( section(CEG_THUNK_STRINGS, read, execute )) \
	static const char	CEG_UNIQNAME1( CEGThunk_Specification_, name )[] = __FUNCDNAME__ ; \
	/* We use extern C so that CEG_UNIQNAME3 can generate the correct symbol in the pragma(comment)) step below */ \
	/* The linker will use this section information to place this next to other CEG_Protect_Function records in the final image!*/ \
	__pragma( section(CEG_THUNK_SECTION, read, execute) )	\
	/* The selectany allows you to define this multiple times, align(16) takes care of debug builds that aren't packed properly otherwise */ \
	/* The allocate(CEG_SECTION_NAME) ensures this winds up with other similar symbols in the final image!*/ \
	static __declspec(align(16)) __declspec(allocate(CEG_THUNK_SECTION))	const	CEG_Protection_Thunk 	CEG_UNIQNAME1( CEGProtect_, name ) =	\
	{	\
		0x51, /* Push ECX */ \
		0xB8, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)Steamworks_VirtualFunctionCheck, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*) CEG_UNIQNAME1( CEGThunk_Specification_, name)	\
	} ; \
	CEG_ForceReference( CEG_UNIQNAME1( CEGProtect_, name ),CEG_UNIQNAME1( CEGThunk_Specification_, name )  )


#define	CEG_Protect_Virtual_Function_Reference( name ) 	\
	CEG_Protection_Thunk 	name =	\
	{	\
		0x51, /* Push ECX */ \
		0xB8, /* mov eax, offset Steamworks_VirtualFunctionCheck */ \
		(void*)NULL, \
		0xFF, /* CALL */ \
		0xD0, /* mod r/M - Call through EAX */ \
		0x59, /* pop ECX */	\
		0xff, /* jmp - partial opcode */	\
		0xe0,  /* jmp eax - full opcode */	\
		0xcc, /* int3's */ \
		(void*)NULL	\
	} ; 




	/* We have to force the linker to include this symbol in the image, in case the target is linked with OPT:REF */ \
	//__pragma( comment(linker, "/INCLUDE:" CEG_UNIQNAME3(_CEGProtect_, __LINE__) ) )



#define	CEG_PROTECT_START_SIGNATURE	0xCCEEFF11
#define	CEG_PROTECT_END_SIGNATURE	0x11ffeeCC 

//
//	DO NOT REFERENCE 
//
//	We specify these symbols here so that the linker will properly 
//	concatenate the CEG sections together in the final image.
//
//	These symbols are only for use by internal code of the CEG library !
//	
//
#ifdef WIN32
extern "C" {
__pragma( section(CEG_SECTION_START_NAME, read, execute) ) 
extern	__declspec(allocate(CEG_SECTION_START_NAME))	const	CEGProtectedFunction	CEG_ProtectionStart ;

__pragma( section(CEG_SECTION_END_NAME, read, execute) ) 
extern	__declspec(allocate(CEG_SECTION_END_NAME))		const	CEGProtectedFunction	CEG_ProtectionEnd ;
}
#endif

//#pragma	comment(merge
		
//
//////////////////////////////////////////////////////////////



#endif	// _CEGCLIENT_H_

//====== Copyright � 1996-2004, Valve Corporation, All rights reserved. =======
//
// Purpose: languages definition
//
//=============================================================================

#include "language.h"
#include "tier0/dbg.h"
#include "tier1/strtools.h"

// NOTE: This has to be the last file included!
#include "tier0/memdbgon.h"


struct Language_t
{	
	const char *m_pchName;
	const char *m_pchShortName;
	const char *m_pchVGUILocalizationName;
	const char *m_pchISO639_1Name;
	ELanguage m_ELanguage;
};


static Language_t s_LanguageNames[] = 
{
	{	"None",					"none",			"None",									"none",		k_Lang_None },
	{	"English",				"english",		"#GameUI_Language_English",				"en",		k_Lang_English },
	{	"German",				"german",		"#GameUI_Language_German",				"de",		k_Lang_German },
	{	"French",				"french",		"#GameUI_Language_French",				"fr",		k_Lang_French },
	{	"Italian",				"italian",		"#GameUI_Language_Italian",				"it",		k_Lang_Italian },
	{	"Korean",				"koreana",		"#GameUI_Language_Korean",				"ko",		k_Lang_Korean },
	{	"Spanish",				"spanish",		"#GameUI_Language_Spanish",				"es",		k_Lang_Spanish },
	{	"Simplified_Chinese",	"schinese",		"#GameUI_Language_Simplified_Chinese",	"zh",		k_Lang_Simplified_Chinese },
	{	"Traditional_Chinese",	"tchinese",		"#GameUI_Language_Traditional_Chinese",	"zh",		k_Lang_Traditional_Chinese },
	{	"Russian",				"russian",		"#GameUI_Language_Russian",				"ru",	k_Lang_Russian },
	{	"Thai",					"thai",			"#GameUI_Language_Thai",				"th",	k_Lang_Thai },
	{	"Japanese",				"japanese",		"#GameUI_Language_Japanese",			"ja",	k_Lang_Japanese },
	{	"Portuguese",			"portuguese",	"#GameUI_Language_Portuguese",			"pt",	k_Lang_Portuguese },
	{	"Polish",				"polish",		"#GameUI_Language_Polish",				"pl",	k_Lang_Polish },
	{	"Danish",				"danish",		"#GameUI_Language_Danish",				"da",	k_Lang_Danish },
	{	"Dutch",				"dutch",		"#GameUI_Language_Dutch",				"nl",	k_Lang_Dutch },
	{	"Finnish",				"finnish",		"#GameUI_Language_Finnish",				"fi",	k_Lang_Finnish },
	{	"Norwegian",			"norwegian",	"#GameUI_Language_Norwegian",			"no",	k_Lang_Norwegian },
	{	"Swedish",				"swedish",		"#GameUI_Language_Swedish",				"sv",	k_Lang_Swedish },
};


//-----------------------------------------------------------------------------
// STATIC
// Purpose: find the language by name
//-----------------------------------------------------------------------------
ELanguage PchLanguageToELanguage( const char *pchShortName )
{
	Assert( ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
	if ( !pchShortName )
		return k_Lang_English;

	for ( int iLang = 0; iLang < Q_ARRAYSIZE(s_LanguageNames); ++iLang )
	{
		if ( !Q_stricmp( pchShortName, s_LanguageNames[iLang].m_pchShortName ) )
		{
			return s_LanguageNames[iLang].m_ELanguage;
		}
	}

	// default to English
	return k_Lang_English;
}


//-----------------------------------------------------------------------------
// STATIC
// Purpose: find the language by ISO 639-1 code
//-----------------------------------------------------------------------------
ELanguage PchISO639_1ToELanguage(const char *pchISO639_1)
{
	Assert( ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
	if ( !pchISO639_1 )
	return k_Lang_English;

	for ( int iLang = 0; iLang < Q_ARRAYSIZE(s_LanguageNames); ++iLang )
	{
		if ( !Q_stricmp( pchISO639_1, s_LanguageNames[iLang].m_pchISO639_1Name ) )
		{
			return s_LanguageNames[iLang].m_ELanguage;
		}
	}

	// default to English
	return k_Lang_English;
}


//-----------------------------------------------------------------------------
// Purpose: return the short string name used for this language by SteamUI
//-----------------------------------------------------------------------------
const char *GetLanguageShortName( ELanguage eLang )
{
	Assert( Q_ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
	if ( s_LanguageNames[ eLang + 1 ].m_ELanguage == eLang )
	{
		return s_LanguageNames[ eLang + 1 ].m_pchShortName;
	}

	Assert( !"enum ELanguage order mismatched from Language_t s_LanguageNames, fix it!" );
	return s_LanguageNames[0].m_pchShortName;
}

//-----------------------------------------------------------------------------
// Purpose: return the short string name used for this language by SteamUI
//-----------------------------------------------------------------------------
const char *GetLanguageName( ELanguage eLang )
{
   Assert( Q_ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
   if ( s_LanguageNames[ eLang + 1 ].m_ELanguage == eLang )
   {
      return s_LanguageNames[ eLang + 1 ].m_pchName;
   }

   Assert( !"enum ELanguage order mismatched from Language_t s_LanguageNames, fix it!" );
   return s_LanguageNames[0].m_pchShortName;
}


//-----------------------------------------------------------------------------
// Purpose: return the short string name used for this language by SteamUI
//-----------------------------------------------------------------------------
const char *GetLanguageVGUILocalization( ELanguage eLang )
{
	Assert( Q_ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
	if ( s_LanguageNames[ eLang + 1 ].m_ELanguage == eLang )
	{
		return s_LanguageNames[ eLang + 1 ].m_pchVGUILocalizationName;
	}

	Assert( !"enum ELanguage order mismatched from Language_t s_LanguageNames, fix it!" );
	return s_LanguageNames[0].m_pchVGUILocalizationName;
}


//-----------------------------------------------------------------------------
// Purpose: return the ISO 639-1 code for this language
//-----------------------------------------------------------------------------
const char *GetLanguageISO639_1Name( ELanguage eLang )
{
	Assert( Q_ARRAYSIZE(s_LanguageNames) == k_Lang_MAX + 1 );
	if ( s_LanguageNames[ eLang + 1 ].m_ELanguage == eLang )
	{
		return s_LanguageNames[ eLang + 1 ].m_pchISO639_1Name;
	}

	Assert( !"enum ELanguage order mismatched from Language_t s_LanguageNames, fix it!" );
	return s_LanguageNames[0].m_pchISO639_1Name;
}


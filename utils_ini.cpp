// utils_ini.cpp

#include "stdafx.h"

//---------------------------------------------------------------------------------------------------------------------
//--- clase CUT2_INI --------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------

//--- Constructores ---------------------------------------------------------------------------------------------------
CUT2_INI::CUT2_INI(LPCTSTR fileName) { 
   m_int  = 0;
   m_long = 0L;
   m_file = fileName;
}

CUT2_INI::~CUT2_INI() { 
   if (m_file.Len()) Flush();
}

int CUT2_INI::LoadInt(LPCTSTR section, LPCTSTR entry, int def) {
   if (!_CRVERIFY(m_file.data)) return 0; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   m_int = ::GetPrivateProfileInt(section, entry, def, m_file);
   return m_int;
}

long CUT2_INI::LoadLong(LPCTSTR section, LPCTSTR entry, long def) {
   TCHAR convert[26];

   if (!_CRVERIFY(m_file.data)) return 0; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   if (!::GetPrivateProfileStringW(section, entry, _T(""), convert, 25, m_file)) return def;
   return m_long = UTL_atol(convert);
}

LPCTSTR CUT2_INI::LoadStr(LPCTSTR section, LPCTSTR entry, LPCTSTR def) {
   int size;
   CUTL_BUFFER buf(10*1024);                          

   if (!_CRVERIFY(m_file.data)) return 0; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   size = ::GetPrivateProfileStringW(section, entry, UTL_Null(def), LPTSTR(buf), 10*1024, m_file);
   CUTL_BUFFER::operator=(buf);    
   return (size) ? data : NULL;
}

BOOL CUT2_INI::Write(LPCTSTR section, LPCTSTR entry, LPCTSTR str) const {
   if (!_CRVERIFY(m_file.data)) return FALSE; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   return ::WritePrivateProfileString(section, entry, str, m_file.data);
}

BOOL CUT2_INI::Write(LPCTSTR section, LPCTSTR entry, int value) const {
   TCHAR convert[10];
   
   if (!_CRVERIFY(m_file.data)) return FALSE; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   UTL_itoa(value, convert, 10);
   return ::WritePrivateProfileString(section, entry, convert, m_file.data);
}

BOOL CUT2_INI::Write(LPCTSTR section, LPCTSTR entry, long value) const {
   TCHAR convert[26];
   
   if (!_CRVERIFY(m_file.data)) return FALSE; //Falta definir el fichero con SetFileName
   _CRCHECK(section && entry);
   UTL_ltoa(value, convert, 10);
   return ::WritePrivateProfileString(section, entry, convert, m_file.data);
}

BOOL CUT2_INI::Delete(LPCTSTR section, LPCTSTR entry) const {
   if (!_CRVERIFY(m_file.data)) return FALSE; //Falta definir el fichero con SetFileName
   _CRCHECK(section);
   return ::WritePrivateProfileString(section, entry, NULL, m_file.data);
}

BOOL CUT2_INI::Flush() const {
   if (!_CRVERIFY(m_file.data)) return FALSE; //Falta definir el fichero con SetFileName
   return ::WritePrivateProfileString(NULL, NULL, NULL, m_file.data);
}                                            

LPCTSTR CUT2_INI::LoadEntries(LPCTSTR section) {
   int size;
   CUTL_BUFFER buf(64*1024);
 
   if (!_CRVERIFY(m_file.data)) return 0; // Falta definir el fichero con SetFileName
   _CRCHECK(section);
   size = ::GetPrivateProfileStringW(section, NULL, _T(""), LPTSTR(buf), 64*1024, m_file);
   Realloc(size+2);
   UTL_memcpy(data, LPTSTR(buf), size+2);      
   return (size) ? data : NULL;
}

LPCTSTR CUT2_INI::LoadSections() {
   int size;
   CUTL_BUFFER buf(10*1024);

   if (!_CRVERIFY(m_file.data)) return 0; //Falta definir el fichero con SetFileName
   size = ::GetPrivateProfileStringW(NULL, NULL, _T(""), LPTSTR(buf), 10*1024, m_file);
   Realloc(size+2);
   UTL_memcpy(data, LPTSTR(buf), size+2);      
   return (size) ? data : NULL;
}

LPCTSTR CUT2_INI::GetEntry(UINT pos) const {
   int i = 0, j;
   
   for (i=0; pos && (j = UTL_strlen((LPTSTR) data + i)); i += j+1, pos--); 
   return UTL_strlen((LPTSTR) data + i) ? (LPTSTR) data + i : NULL;
}



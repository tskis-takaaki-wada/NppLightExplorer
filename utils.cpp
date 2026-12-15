// utils.cpp

#include "stdafx.h"

//*************************************************************************************************************************
//*************************************************************************************************************************
//*************************************************************************************************************************
//*** Area LOCAL **********************************************************************************************************
//*************************************************************************************************************************
//*************************************************************************************************************************

void StripLeadingChar(CUTL_BUFFER& text, TCHAR leadingCh) {
   UINT len = text.Len();

   if (!len) return;
   if (text[0] == leadingCh) text.RemoveCar(0);
}

void StripLeadingBackslash (CUTL_BUFFER& directory) {
   UINT len = directory.Len();

   if (len <= 1) return;
   if (directory[0] == PATH_DIR_DELIMITER) directory.RemoveCar(0);
}	

void StripTrailingChar(CUTL_BUFFER& text, TCHAR traillingCh) {
	UINT len = text.Len();
	
	if (!len) return;
	if (text[len -1] == traillingCh) text[len -1] = _T('\0');
}


void StripTrailingBackslash (CUTL_BUFFER& directory) {
	UINT len = directory.Len();
	
	// if Directory is of the form '\', don't do it.
	if (len <= 1) return;
	if (directory[len -1] == PATH_DIR_DELIMITER) 
      directory[len -1] = _T('\0');
}


void EnsureTrailingBackslash (CUTL_BUFFER& directory) {
	UINT len = directory.Len();

	if (!len || directory[len -1] != PATH_DIR_DELIMITER) 
      directory.InsCar(PATH_DIR_DELIMITER, len);
}
	

void EnsureLeadingBackslash(CUTL_BUFFER& directory) {
	if (!directory || directory[0] != PATH_DIR_DELIMITER)
		directory.InsCar(PATH_DIR_DELIMITER, 0);
}

BOOL AttributesMatch(DWORD targetAttributes, DWORD fileAttributes) { 
	return ((_A_SUBDIR & targetAttributes) == (_A_SUBDIR & fileAttributes));
}


// Funciones locales de apoyo

int UTL_strcmp(const TCHAR *string1, const TCHAR *string2) {
   if (!string1 && !string2) return 0;
   if (!string1) return -1;
   if (!string2) return 1;
   return lstrcmp(string1, string2);
}

int UTL_stricmp(const TCHAR *string1, const TCHAR *string2) {
   if (!string1 && !string2) return 0;
   if (!string1) return -1;
   if (!string2) return 1;
   return lstrcmpi(string1, string2);
}

int UTL_strncmp(const TCHAR *string1, const TCHAR *string2, size_t count ) {
   if (!string1 && !string2) return 0;
   if (!string1) return -1;
   if (!string2) return 1;
   LPTSTR a1,a2;
   int result;
   _CRVERIFY(a1 = (LPTSTR) UTL_alloc(count +1, sizeof(TCHAR)));
   _CRVERIFY(a2 = (LPTSTR) UTL_alloc(count +1, sizeof(TCHAR)));
   UTL_strncpy(a1, string1, count); a1[count] = _T('\0');
   UTL_strncpy(a2, string2, count); a2[count] = _T('\0');
   result = lstrcmp(a1, a2);
   UTL_free(a1);
   UTL_free(a2);
   return result;
}


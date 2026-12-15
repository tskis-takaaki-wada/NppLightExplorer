// utils_path.cpp

#include "stdafx.h"

//---------------------------------------------------------------------------------------------------------------------
//--- clase CUTL_PATH -------------------------------------------------------------------------------------------------
//---------------------------------------------------------------------------------------------------------------------

//--- Constructores -------------------------------------------------------------------------------------------------------

CUTL_PATH::CUTL_PATH() {
   xInit();
}

CUTL_PATH::CUTL_PATH(const CUTL_PATH &other) {
   xInit();
   m_path = other.m_path;
}

CUTL_PATH::CUTL_PATH(LPCTSTR path) {
   xInit();
   m_path = path;
}

CUTL_PATH::CUTL_PATH(SPECIALDIR specialDir) {
   xInit();
   switch (specialDir) {
      case DIR_CURRENT: CurrentDirectory(); break;
      case DIR_WINDOWS: WindowsDirectory(); break;
      case DIR_SYSTEM:  SystemDirectory();  break;
      case DIR_TEMP:    TempDirectory();    break;
      default: _CRCHECK(FALSE);
   }
}

CUTL_PATH::~CUTL_PATH() {
   xClose();
}


//--- métodos de carga y/o configuración ----------------------------------------------------------------------------------

void CUTL_PATH::Set(LPCTSTR path) {
   m_path = path;
}

void CUTL_PATH::SetDrive(TCHAR driveLeter) {
   CUTL_BUFFER drive(2);
   CUTL_BUFFER directory;
   CUTL_BUFFER name;
   CUTL_BUFFER extension;
   drive[0] = driveLeter;
   GetComponents(NULL, &directory, &name, &extension);
   SetComponents(drive, directory, name, extension);
}

void CUTL_PATH::SetDriveDirectory(LPCTSTR pDriveDirectory) {
   CUTL_BUFFER driveDirectory = pDriveDirectory;
   CUTL_BUFFER name;
   CUTL_BUFFER extension;

   EnsureTrailingBackslash(driveDirectory);

   GetComponents(NULL, NULL, &name, &extension);
   SetComponents(NULL, driveDirectory, name, extension);
}

void CUTL_PATH::SetDirectory(LPCTSTR pDirectory, BOOL ensureAbsolute) {
   CUTL_BUFFER drive;
   CUTL_BUFFER directory = pDirectory;
   CUTL_BUFFER name;
   CUTL_BUFFER extension;

   if (ensureAbsolute) EnsureLeadingBackslash(directory);
   EnsureTrailingBackslash(directory);		
   GetComponents(&drive, NULL, &name, &extension);
   SetComponents(drive, directory, name, extension);
}

void CUTL_PATH::SetName(LPCTSTR pName) {
   CUTL_BUFFER drive;
   CUTL_BUFFER directory;
   CUTL_BUFFER extension;

   GetComponents (&drive, &directory, NULL, &extension);
   SetComponents (drive, directory, pName, extension);
}

void CUTL_PATH::SetNameExtension(LPCTSTR pNameExtension) {
   CUTL_BUFFER drive;
   CUTL_BUFFER directory;

   GetComponents (&drive, &directory, NULL, NULL);
   SetComponents (drive, directory, pNameExtension, NULL);	
}

void CUTL_PATH::SetExtension(LPCTSTR pExtension) {
   CUTL_BUFFER drive;
   CUTL_BUFFER directory;
   CUTL_BUFFER name;

   GetComponents (&drive, &directory, &name, NULL);
   SetComponents (drive, directory, name, pExtension);
}

void CUTL_PATH::AppendDirectory(LPCTSTR pSubDirectory) {
   CUTL_BUFFER drive;
   CUTL_BUFFER directory;
   CUTL_BUFFER subDirectory = pSubDirectory;
   CUTL_BUFFER name;
   CUTL_BUFFER extension;

   if (!subDirectory.Len()) return;
   // strip out any preceeding backslash		
   StripLeadingBackslash(subDirectory);
   EnsureTrailingBackslash(subDirectory);
   GetComponents(&drive, &directory, &name, &extension);
   EnsureTrailingBackslash(directory);
   SetComponents(drive, directory.Cat(subDirectory), name, extension);
}

void CUTL_PATH::UpDirectory(CUTL_BUFFER* pLastDirectory) {
   CUTL_BUFFER directory;
   UINT        delimiter;

   GetDirectory(directory);	
   StripTrailingBackslash(directory);
   if(!directory.Len()) return;
   _CRVERIFY(directory.ReverseFind(PATH_DIR_DELIMITER, delimiter));
   if (pLastDirectory != NULL) {
      *pLastDirectory = LPCTSTR(directory) + delimiter;
      StripLeadingBackslash(*pLastDirectory);
   }
   if (delimiter >= 0)
      directory[delimiter] = _T('\0');
   SetDirectory(directory);
}

void CUTL_PATH::SetComponents (LPCTSTR drive, LPCTSTR directory, LPCTSTR name, LPCTSTR extension) {
   m_path.Realloc(_MAX_PATH);
   _tmakepath(m_path, drive, directory, name, extension);
}


//--- métodos automáticos de crecaión de rutas ----------------------------------------------------------------------------

void CUTL_PATH::CurrentDirectory() {
   CUTL_BUFFER driveDirectory(_MAX_PATH);

   _tgetcwd(driveDirectory, _MAX_PATH);
   Clear();
   SetDriveDirectory(driveDirectory);
}

void CUTL_PATH::WindowsDirectory() {
   CUTL_BUFFER driveDirectory(_MAX_PATH);

   GetWindowsDirectory(driveDirectory, _MAX_PATH);
   Clear();
   SetDriveDirectory(driveDirectory);
}

void CUTL_PATH::SystemDirectory() {
   CUTL_BUFFER driveDirectory(_MAX_PATH);

   GetSystemDirectory(driveDirectory, _MAX_PATH);
   Clear();
   SetDriveDirectory(driveDirectory);
}

void CUTL_PATH::TempDirectory() {
   m_path.Realloc(_MAX_PATH);
   ::GetTempPath(_MAX_PATH, m_path);
   SetNameExtension(_T(""));	
}

void CUTL_PATH::MakeRoot() {
   SetDirectory(_T(""));
   SetNameExtension(_T(""));
}

void CUTL_PATH::Clear() {
   m_path = NULL;
}


//--- métodos de consulta de datos ----------------------------------------------------------------------------------------

void CUTL_PATH::GetDrive(CUTL_BUFFER &drive) const {
   GetComponents(&drive, NULL, NULL, NULL);
}

void CUTL_PATH::GetDriveDirectory(CUTL_BUFFER &driveDirectory) const {
	CUTL_BUFFER drive, directory;

	GetComponents(&drive, &directory);
	driveDirectory = drive;
	if (drive.Len()) 
		driveDirectory += directory.InsCar(PATH_DRIVE_DELIMITER, 0);
}

void CUTL_PATH::GetDirectory(CUTL_BUFFER &directory) const {
   GetComponents(NULL, &directory, NULL, NULL);
}

void CUTL_PATH::GetName(CUTL_BUFFER &name) const {
   GetComponents(NULL, NULL, &name, NULL);
}

void CUTL_PATH::GetNameExtension(CUTL_BUFFER &nameExtension) const {
   CUTL_BUFFER name, ext;

   GetComponents(NULL, NULL, &name, &ext);
   nameExtension = name;                                     
   if (ext.Len())
   nameExtension += ext.InsCar(PATH_EXT_DELIMITER, 0);
}

void CUTL_PATH::GetExtension(CUTL_BUFFER &extension) const {
   GetComponents(NULL, NULL, NULL, &extension);
}

void CUTL_PATH::GetComponents(CUTL_BUFFER *pDrive, CUTL_BUFFER *pDir, CUTL_BUFFER *pName, CUTL_BUFFER *pExt) const {
   if (!m_path) {
      if (pDrive) pDrive->Realloc(0);
      if (pDir)   pDir->Realloc(0);
      if (pName)  pName->Realloc(0);
      if (pExt)   pExt->Realloc(0);
      return;
   }
   if (pDrive) pDrive->Realloc(_MAX_DRIVE + 1);
   if (pDir)   pDir->Realloc(  _MAX_DIR + 1);
   if (pName)  pName->Realloc( _MAX_FNAME + 1);
   if (pExt)   pExt->Realloc(  _MAX_EXT + 1);
   _tsplitpath(m_path, 
      (pDrive ? LPTSTR(*pDrive) : NULL),
      (pDir   ? LPTSTR(*pDir)   : NULL),
      (pName  ? LPTSTR(*pName)  : NULL),
      (pExt   ? LPTSTR(*pExt)   : NULL)
   );
	// DOS's _splitpath returns "d:", we return "d"
	if (pDrive) StripTrailingChar (*pDrive, PATH_DRIVE_DELIMITER);
	// DOS's _splitpath returns "\dir\subdir\", we return "\dir\subdir"	
	if (pDir)   StripTrailingBackslash (*pDir);
	// DOS's _splitpath returns ".ext", we return "ext"	
	if (pExt)   StripLeadingChar (*pExt, PATH_EXT_DELIMITER);		
}

BOOL CUTL_PATH::GetFullyQualified(CUTL_BUFFER& fullyQualified) const {
   _CRVERIFY(fullyQualified.Realloc(_MAX_PATH +1));
   return _tfullpath(fullyQualified, m_path.GetSafe(), _MAX_PATH +1) ? TRUE : FALSE;
}

BOOL CUTL_PATH::GetTime(CCR3_DATE &date) const { 
   struct _stat s;

   if (!_tstat(m_path, &s)) {
      struct tm *tReg = localtime(&(s.st_mtime));
      if (tReg == NULL) return FALSE;
      _CRVERIFY(date.SetDate(tReg->tm_year + 1900, tReg->tm_mon +1, tReg->tm_mday));
      _CRVERIFY(date.SetTime(tReg->tm_hour, tReg->tm_min, tReg->tm_sec));
	  return TRUE;
   }
   return FALSE;	
}

//--- métodos de actuación sobre la unidad --------------------------------------------------------------------------------

BOOL CUTL_PATH::IsRemovableDrive() const {
   CUTL_PATH rootPath = *this;
   rootPath.MakeRoot ();
   return (GetDriveType(rootPath) == DRIVE_REMOVABLE);
}

BOOL CUTL_PATH::IsCDRomDrive() const {
   CUTL_PATH rootPath = *this;
   rootPath.MakeRoot ();
   return (GetDriveType(rootPath) == DRIVE_CDROM);
}

BOOL CUTL_PATH::IsNetworkDrive() const {
   CUTL_PATH rootPath = *this;
   rootPath.MakeRoot ();
   return (GetDriveType(rootPath) == DRIVE_REMOTE);
}

BOOL CUTL_PATH::IsRAMDrive() const {
   CUTL_PATH rootPath = *this;
   rootPath.MakeRoot ();
   return (GetDriveType(rootPath) == DRIVE_RAMDISK);
}

LONG CUTL_PATH::DriveTotalSpaceBytes() const {
   DWORD	nSectorsPerCluster;
   DWORD	nBytesPerSector;
   DWORD	nFreeClusters;
   DWORD	nClusters;

   if (!xGetDiskFreeSpace(&nSectorsPerCluster, &nBytesPerSector, &nFreeClusters, &nClusters)) return 0;
   return nClusters * nSectorsPerCluster * nBytesPerSector;
}

LONG CUTL_PATH::DriveFreeSpaceBytes() const {
   DWORD	nSectorsPerCluster;
   DWORD	nBytesPerSector;
   DWORD	nFreeClusters;
   DWORD	nClusters;

   if (!xGetDiskFreeSpace(&nSectorsPerCluster, &nBytesPerSector, &nFreeClusters, &nClusters)) return 0;
   return nFreeClusters * nSectorsPerCluster * nBytesPerSector;
}

LONG CUTL_PATH::GetDriveClusterSize() const {
   DWORD	nSectorsPerCluster;
   DWORD	nBytesPerSector;
   DWORD	nFreeClusters;
   DWORD	nClusters;

   if (!xGetDiskFreeSpace(&nSectorsPerCluster, &nBytesPerSector, &nFreeClusters, &nClusters)) return 0;
   return nSectorsPerCluster * nBytesPerSector;
}


//--- métodos de actuación sobre el directorio ----------------------------------------------------------------------------

BOOL CUTL_PATH::DirectoryExists() const {
   /*
	   Win32 Effect:		To determine if the directory exists, we need to
						   create a test path with a wildcard (*.*) extension
						   and see if FindFirstFile returns anything.  We don't
						   use CPath::FindFirst() because that routine parses out
						   '.' and '..', which fails for empty directories.
   */
   CUTL_PATH testPath = *this;
   WIN32_FIND_DATA findData;
   BOOL gotFile;

   testPath.SetNameExtension(PATH_WILD_NAME_EXT);
   HANDLE hFindFile = FindFirstFile(testPath, &findData);	//find anything in the path
   gotFile = (hFindFile != INVALID_HANDLE_VALUE);
   if (hFindFile != NULL) FindClose(hFindFile); //make sure to close the file
   return gotFile; 
}

BOOL CUTL_PATH::IsDirectoryEmpty() const {
	CUTL_PATH fileSpec = *this;
	
	fileSpec.SetNameExtension(PATH_WILD_NAME_EXT);
	return !fileSpec.FindFirst();
}

BOOL CUTL_PATH::CreateDirectory(BOOL createIntermediates) {
   CUTL_BUFFER pathText(m_path);
   BOOL result;
   UINT delimiter;

   StripTrailingBackslash(pathText);
   result = (_tmkdir(pathText) ==  0);
   if (!result)
      ChangeDirectory();
   if (!result && createIntermediates) {
      if (!pathText.ReverseFind(PATH_DIR_DELIMITER, delimiter)) return FALSE;
      pathText[delimiter] = _T('\0');
      CUTL_PATH subPath = pathText;

      if (subPath.CreateDirectory()) 
         return CreateDirectory (FALSE);
      else 
         return FALSE;
   }
   return result;
}

//-------------------------------------------------------------
// Pre     :
// Post    : Return TRUE if deleted OK
// Globals :
// I/O     :
// Task    : Remove the directory. Even if it is not empty
//-------------------------------------------------------------
BOOL CUTL_PATH::RemoveDirectory() {
   // Delete the directory's content
   if(!RemoveDirectoryContent()) return FALSE;

   // Make sure there is no enumeration in progress,
   // otherwise we we'll get an error (sharing violation) because
   // that search keeps an open handle for this directory
   xClose();
    
    // Deleting this directory (and only if it's empty)
	CUTL_BUFFER driveDirectory;

   if (m_path[0] == _T('\\') && m_path[1] == _T('\\')) // Es un UNC
      driveDirectory = m_path.GetSafe();
   else
      GetDriveDirectory(driveDirectory);
	if ((driveDirectory[driveDirectory.Len() - 1] == _T('\\') || driveDirectory[driveDirectory.Len() - 1] == '/')) driveDirectory[driveDirectory.Len() - 1] = _T('\0');
   return ::RemoveDirectory(driveDirectory) ? TRUE : FALSE; 
}

//-------------------------------------------------------------
// Pre     :
// Post    : Return TRUE if deleted OK
// Globals :
// I/O     :
// Task    : Delete everything in the directory
//-------------------------------------------------------------
BOOL CUTL_PATH::RemoveDirectoryContent() {
   // Deleting the directory's content
   // Iterate the content of the directory and delete it
   CUTL_PATH   iterator(*this);
   BOOL        bResult = TRUE;

   // Deleting all contained files
   iterator.SetNameExtension(_T("*.*"));
   BOOL bIterating = iterator.FindFirst(_A_NORMAL | _A_ARCH | _A_HIDDEN | _A_SYSTEM | _A_RDONLY);
   while(bIterating) {
     bResult = iterator.Delete(TRUE);
     if(!bResult) break;
     iterator.SetNameExtension(_T("*.*"));
     bIterating = iterator.FindFirst(_A_NORMAL | _A_ARCH | _A_HIDDEN | _A_SYSTEM | _A_RDONLY);
   }
   if(!bResult) return FALSE;
   // Deleting all contained directories
   iterator.SetNameExtension(_T("*.*"));
   bIterating = iterator.FindFirst(_A_HIDDEN | _A_SUBDIR);
   while(bIterating) {
     bResult = iterator.RemoveDirectory();
     if(!bResult) break;
     iterator.SetNameExtension(_T("*.*"));
     iterator.UpDirectory();
     bIterating = iterator.FindFirst(_A_HIDDEN | _A_SUBDIR);
   }
   return bResult;
}

BOOL CUTL_PATH::ChangeDirectory() {
   CUTL_BUFFER driveDirectory;
   GetDriveDirectory(driveDirectory);
	return (_tchdir(driveDirectory) == 0);
}

//--- métodos de actuación sobre el fichero -------------------------------------------------------------------------------

BOOL CUTL_PATH::Exists() const {
   WIN32_FIND_DATA findData;
   HANDLE searchHandle = FindFirstFile(m_path, &findData);
   BOOL result = (searchHandle != INVALID_HANDLE_VALUE);
   FindClose(searchHandle);
   return result; 
}

LONG CUTL_PATH::GetSize() const {
   struct _stat s;
   if (_tstat(m_path, &s) != 0) return 0;
   return (s.st_size);
}

BOOL CUTL_PATH::Delete(BOOL evenIfReadOnly) {
   //REMOVE will not actually remove read only files
   //so we might want to set the readonly property
   //off
   //if(evenIfReadOnly && _waccess((const wchar_t*)(LPCTSTR)m_path, _S_IWRITE) != -1) { //does the file have write access
   if(evenIfReadOnly) { //does the file have write access
      if(_tchmod(m_path, _S_IWRITE) == -1) 
         return FALSE;
   }
   return !_tremove(m_path);
}

BOOL CUTL_PATH::Rename(LPCTSTR newPath) {
   return !_trename(m_path, newPath);
}

BOOL CUTL_PATH::FindFirst(DWORD attributes) {
/* Effect:		Find the first file that meets this path and the specified attributes.
  	Arguments:	dwAttributes
				   These constants specify the current attributes 
				   of the file or directory specified by the function.
				   The attributes are represented by the following 
				   manifest constants:

				   _A_ARCH		Archive. Set whenever the file is changed, and cleared by the BACKUP 
							      command.
				   _A_HIDDEN   Hidden file. Not normally seen with the DIR command, unless the /AH option 
							      is used. Returns information about normal files as well as files with this attribute.
				   _A_NORMAL   Normal. File can be read or written to without restriction.
				   _A_RDONLY   Read-only. File cannot be opened for writing, and a file with the same name cannot be created. 
				   _A_SUBDIR   Subdirectory.
				   _A_SYSTEM   System file. Not normally seen with the DIR command, unless the /AS option is used.

				   Multiple constants can be combined with the OR operator (|).

	Note:		   These attributes do not follow a simple additive logic. Note that _A_NORMAL is 0x00, so it effectively cannot be
				   removed from the attribute set. You will therefore always get normal files, and may also get Archive, Hidden, etc.,
				   if you specify those attributes. 

  See Also:	   FindNextFile, FindFirstSubdirectory.
*/
   BOOL gotFile;
   BOOL wantSubdirectory = (_A_SUBDIR & attributes);
   WIN32_FIND_DATA findData;

   // Close handle to any previous enumeration
   xClose();

   m_findFileAttributes = attributes;
   m_hFindFile = FindFirstFile(m_path, &findData);
   gotFile = (m_hFindFile != INVALID_HANDLE_VALUE);
   while (gotFile) {
		// ii. compare candidate to attributes
		if (!AttributesMatch(m_findFileAttributes, findData.dwFileAttributes)) goto GetAnother;
		if (wantSubdirectory && (findData.cFileName[0] == '.')) goto GetAnother;
		// iii. found match; prepare result
		if (_A_SUBDIR & m_findFileAttributes) StripTrailingBackslash(m_path);
		SetNameExtension(findData.cFileName);
      if (_A_SUBDIR & attributes)
         EnsureTrailingBackslash(m_path);
		return TRUE;
		// iv. not found match; get another
	GetAnother:
		gotFile = FindNextFile(m_hFindFile, &findData);
	}
	return FALSE;
}

BOOL CUTL_PATH::FindNext() {
   WIN32_FIND_DATA findData;

   _CRCHECK(m_hFindFile);
   while (FindNextFile(m_hFindFile, &findData) != FALSE) {
      if (AttributesMatch(m_findFileAttributes, findData.dwFileAttributes)) {
         if (_A_SUBDIR & m_findFileAttributes) {
            UpDirectory();
            AppendDirectory(findData.cFileName);
         }
         else
            SetNameExtension (findData.cFileName);
         return TRUE;
      }
   }
   return FALSE;
}


//operadores --------------------------------------------------------------------------------------------------------------

BOOL CUTL_PATH::IsEmpty()  const {
   return !m_path;
}

BOOL CUTL_PATH::IsValid () const {
/* Effect:        Determine whether lpszFileName is valid. A filename
                  is valid if it contains only legal characters, doesn't
                  have repeated contiguous subdirectory delimiters, has at 
                  most one drive delimiter, has at most one extension 
                  delimiter, and all components fit within maximum sizes.

                  This routine does *not* determine if a file exists, or
                  even if it could exist relative to the user's directory
                  hierarchy.  Its tests are for lexical correctness only.

   See Also:      CPath::Exists.
*/
   SECURITY_ATTRIBUTES sa;

   HANDLE fHandle = CreateFile(
      m_path,                // pointer to name of the file 
      0,                     // access (read-write) mode 
      0,                     // share mode 
      &sa,                   // pointer to security descriptor 
      OPEN_EXISTING,         // how to create 
      FILE_ATTRIBUTE_NORMAL, // file attributes 
      NULL                   // handle to file with attributes to copy  
   );
   BOOL result = (fHandle != INVALID_HANDLE_VALUE);

   if (result) CloseHandle(fHandle);
   return result;
}

BOOL CUTL_PATH::IsWild ()  const {
   UINT pos;
   return m_path.FindOneOf(PATH_WILD_SET, pos);
}

CUTL_PATH& CUTL_PATH::operator= (const CUTL_PATH &other) {
   if (this == &other) return *this;
   m_path = other.m_path;
   return *this;
}

CUTL_PATH& CUTL_PATH::operator= (LPCTSTR path) {
   m_path = path;
   return *this;
}

CUTL_PATH::operator LPCTSTR() const {
   return (LPCTSTR) m_path;
}

BOOL CUTL_PATH::operator == (const CUTL_PATH &other) const {
	CUTL_BUFFER fullyQualified1, fullyQualified2;
	
	GetFullyQualified(fullyQualified1);
	other.GetFullyQualified(fullyQualified2);
	return (UTL_stricmp(fullyQualified1, fullyQualified2) == 0);
}

    
//--- otros métodos -------------------------------------------------------------------------------------------------------

void CUTL_PATH::xInit() {
   m_findFileAttributes = 0;
   m_hFindFile = NULL;
}

void CUTL_PATH::xClose() {
   if(m_hFindFile != NULL) {
      FindClose(m_hFindFile);
      m_hFindFile =NULL;
   }
}

BOOL CUTL_PATH::xGetDiskFreeSpace(LPDWORD pSectorsPerCluster, LPDWORD pBytesPerSector, LPDWORD pFreeClusters, LPDWORD pClusters) const {
	CUTL_PATH rootPath = *this;

	rootPath.MakeRoot ();
	return ::GetDiskFreeSpace(rootPath,  pSectorsPerCluster, pBytesPerSector, pFreeClusters, pClusters);
}



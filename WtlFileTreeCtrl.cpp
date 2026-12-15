/*
Module : WtlFileTreeCtrl.cpp
Purpose: Interface for an WTL class which provides a tree control similiar 
         to the left hand side of explorer

Copyright (c) 2003 by iLYA Solnyshkin. 
E-mail: isolnyshkin@yahoo.com 
All rights reserved.

Modified by Jose J Sanjos・
E-mail: dengGB.balandro@gmail.com
*/

#include <windows.h>
#include "stdafx.h"
#include "lightExplorerDlg.h"
#include "WtlFileTreeCtrl.h"
#include "Notepad_plus_msgs.h"
#include "sysMsg.h"

#include <winnetwk.h>


int CSystemImageList::m_nRefCount = 0;

// ネットワーク(リモート)ドライブ/UNC かどうか判定
static bool IsRemoteDrivePath(LPCTSTR path)
{
	if (!path || !path[0])
		return false;

	// UNC パス (\\server\share\...) はネットワーク扱い
	if (path[0] == _T('\\') && path[1] == _T('\\'))
		return true;

	// ドライブレター形式 (X:\...) の場合
	if (path[1] == _T(':'))
	{
		TCHAR root[4] = { path[0], _T(':'), _T('\\'), _T('\0') };
		return GetDriveType(root) == DRIVE_REMOTE;
	}

	return false;
}

static bool PathLooksLikeFolder(LPCTSTR p)
{
	if (!p) return false;
	size_t len = _tcslen(p);
	return (len > 0 && p[len - 1] == _T('\\'));
}

////////////////////////////// Implementation of CSystemImageList /////////////////////////////////

CSystemImageList::CSystemImageList()
{
  // We need to implement reference counting to 
  // overcome an limitation whereby you cannot
  // have two CImageLists attached to the one underlyinh
  // HIMAGELIST.
  if (m_nRefCount == 0)
  {
    // Attach to the system image list
    SHFILEINFO sfi;
    HIMAGELIST hSystemImageList = (HIMAGELIST) SHGetFileInfo( _T("C:\\"), 0, &sfi, sizeof(SHFILEINFO), SHGFI_SYSICONINDEX | SHGFI_SMALLICON );
    m_ImageList.Attach( hSystemImageList );
  }  
  // Increment the reference count
  m_nRefCount++;
}

CSystemImageList::~CSystemImageList()
{
  //Decrement the reference count
  m_nRefCount--;  

  if( m_nRefCount == 0 )
  {
    // Detach from the image list to prevent problems on 95/98 where
    // the system image list is shared across processes
    m_ImageList.Detach();
  }
}

CImageList* CSystemImageList::GetImageList() {
  return &m_ImageList;
}

////////////////////////////// Implementation of CWtlFileTreeCtrl /////////////////////////////////
BOOL CWtlFileTreeCtrl::SubclassWindow(lightExplorerDlg* ownerDockingDlgInterface, HWND hWnd, LPTSTR iniFilePath) {
	BOOL bRet = CWindowImpl<CWtlFileTreeCtrl, CTreeViewCtrl>::SubclassWindow(hWnd);
	if(bRet) {
		m_ownerDockingDlgInterface = ownerDockingDlgInterface;
		m_iniFilePath = iniFilePath;

		CUT2_INI	confIni(m_iniFilePath.GetSafe());

		m_useSystemIcons = confIni.LoadInt(_T("LightExplorer"), _T("useSystemIcons"), 1) ? true : false;

		// ★追加：リモート最適化の設定（デフォルトはすべてON）
		m_remoteUseFileAttributes = confIni.LoadInt(_T("Performance"), _T("remoteUseFileAttributes"), 1) ? true : false;
		m_remoteDisableOverlays = confIni.LoadInt(_T("Performance"), _T("remoteDisableOverlays"), 1) ? true : false;
		m_remoteSameSelectedIcon = confIni.LoadInt(_T("Performance"), _T("remoteSameSelectedIcon"), 1) ? true : false;

		PostMessage(WM_POPULATE_TREE);
	}
	return bRet;
}

void CWtlFileTreeCtrl::OnViewRefresh() {
	// Insert roots
	InsertRoots();

	// Get the item which is currently selected
	HTREEITEM hSelItem = GetSelectedItem();
	tstring sItem  = GetItemTag(hSelItem);
	BOOL bExpanded = (GetChildItem(hSelItem) != NULL); 

	// Display the folder items in the tree
	if(sItem == _T("")) 
		DisplayDrives(m_hMyComputerRoot);
	else
		DisplayPath(sItem.c_str(), hSelItem);
}

void CWtlFileTreeCtrl::InsertRoots() {
	try {
		m_hMyFavoritesRoot = AddSystemRoot(CSIDL_FAVORITES, ROOT_FAVORITES);
		m_hMyComputerRoot = AddSystemRoot(CSIDL_DRIVES, ROOT_MY_COMPUTER);
		m_hNetworkRoot = AddSystemRoot(CSIDL_NETWORK, ROOT_NETWORK);
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::InsertRoots."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

HTREEITEM CWtlFileTreeCtrl::AddSystemRoot(int nFolder, LPCTSTR defaultName) {
	try {
		// Add a 'system' root
		CUTL_BUFFER itemName;
		int			nIcon = 0;
		int			nSelIcon = 0;

		// Get the localized name and correct icons for nFolder
		LPITEMIDLIST lpMCPidl;

		if (SUCCEEDED(SHGetSpecialFolderLocation(NULL, nFolder, &lpMCPidl))) {
			SHFILEINFO sfi;
			if (SHGetFileInfo((LPCTSTR)lpMCPidl, 0, &sfi, sizeof(sfi), SHGFI_PIDL | SHGFI_DISPLAYNAME))
				itemName = sfi.szDisplayName;
			else
				itemName = defaultName;

			nIcon = GetIconIndex(lpMCPidl);
			nSelIcon = GetSelIconIndex(lpMCPidl);

			//Free up the pidl now that we are finished with it
			m_pMalloc->Free(lpMCPidl);

			//Add it to the tree control
			TV_INSERTSTRUCT tvis;

			ZeroMemory( &tvis, sizeof(TV_INSERTSTRUCT) );
			tvis.hParent				= TVI_ROOT;
			tvis.hInsertAfter			= TVI_LAST;
			tvis.item.mask				= TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_TEXT | TVIF_PARAM;
			tvis.item.pszText			= (LPTSTR)itemName.GetSafe();
			tvis.item.iImage			= nIcon;
			tvis.item.iSelectedImage	= nSelIcon;
			tvis.item.cChildren			= true;

			CCustomItemInfo* pCii = new CCustomItemInfo(itemName.GetSafe(), defaultName, CCustomItemInfo::ROOT, NULL);
			tvis.item.lParam			= (LPARAM)pCii;
			return InsertItem(&tvis);
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::AddSystemRoot."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return NULL;
}


int CWtlFileTreeCtrl::CompareByFilenameNoCase(tstring element1, tstring element2) {
	std::transform( element1.begin(), element1.end(), element1.begin(), toupper );
	std::transform( element2.begin(), element2.end(), element2.begin(), toupper );
	return lstrcmpi( element1.c_str(), element2.c_str() );
}

LPCTSTR CWtlFileTreeCtrl::GetSelectedPath() {
  return GetItemTag(GetSelectedItem());
}

LPCTSTR CWtlFileTreeCtrl::GetItemDisplayString(HTREEITEM hItem) {
	if (hItem == NULL) return _T("");
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetItemTag"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return NULL;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		return pCii->getDisplayString();
	}
}

bool CWtlFileTreeCtrl::SetItemDisplayString(HTREEITEM hItem, LPCTSTR newDisplayString) {
	if (hItem == NULL || !UTL_strlen(newDisplayString)) return false;
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::SetItemDisplayString"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return false;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		pCii->setDisplayString(newDisplayString);
		return true;
	}
}


LPCTSTR CWtlFileTreeCtrl::GetItemTag(HTREEITEM hItem) {
	if (hItem == NULL) return _T("");
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetItemTag"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return NULL;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		return pCii->getTag();
	}
}

bool CWtlFileTreeCtrl::SetItemTag(HTREEITEM hItem, LPCTSTR newTag) {
	if (hItem == NULL || !UTL_strlen(newTag)) return false;
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetItemTag"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return false;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		pCii->setTag(newTag);
		return true;
	}

}

int CWtlFileTreeCtrl::GetItemType(HTREEITEM hItem) {
	if (hItem == NULL) return 0;
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetItemTag"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return 0;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		return pCii->getType();
	}
}

NETRESOURCE* CWtlFileTreeCtrl::GetNetworkResource(HTREEITEM hItem) {
	if (hItem == NULL) return NULL;
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetNetworkResource"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return NULL;
	}
	else {
		CCustomItemInfo* pCii = (CCustomItemInfo*)tvi.lParam;

		return pCii->getNetSource();
	}
}

CCustomItemInfo* CWtlFileTreeCtrl::GetItemCustomInfo(HTREEITEM hItem) {
	if (hItem == NULL) return NULL;
	
	TV_ITEM tvi;

	ZeroMemory(&tvi, sizeof(TV_ITEM));
	tvi.mask	= TVIF_PARAM;
	tvi.hItem	= hItem;
	if(!GetItem(&tvi)) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::GetNetworkResource"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		return NULL;
	}
	else {
		return (CCustomItemInfo*)tvi.lParam;
	}
}

int CWtlFileTreeCtrl::GetIconIndex(HTREEITEM hItem) {
	TV_ITEM tvi;
	ZeroMemory( &tvi, sizeof(TV_ITEM) );
	tvi.mask	= TVIF_IMAGE;
	tvi.hItem	= hItem;
	if( GetItem( &tvi ) )
		return tvi.iImage & 0x000000ff;
	else
		return -1;
}

int CWtlFileTreeCtrl::GetIconIndex(const CUTL_BUFFER sFilename)
{
	SHFILEINFO sfi;
	ZeroMemory(&sfi, sizeof(SHFILEINFO));

	const bool isRemote = IsRemoteDrivePath(sFilename.GetSafe());

	UINT  flags = SHGFI_SYSICONINDEX | SHGFI_SMALLICON;
	DWORD attrs = 0;

	// ★設定ONのときだけ USEFILEATTRIBUTES を付ける
	if (isRemote && m_remoteUseFileAttributes)
	{
		flags |= SHGFI_USEFILEATTRIBUTES;  // ←上書きではなくOR（バグ修正）[3](https://deepwiki.com/notepad-plus-plus/nppPluginList/2.1-64-bit-plugin-catalog)
		attrs = PathLooksLikeFolder(sFilename.GetSafe())
			? FILE_ATTRIBUTE_DIRECTORY
			: FILE_ATTRIBUTE_NORMAL;
	}

	if (SHGetFileInfo(sFilename.GetSafe(), attrs, &sfi, sizeof(SHFILEINFO), flags) == 0)
		return -1;

	return sfi.iIcon;
}

int CWtlFileTreeCtrl::GetIconIndex(LPITEMIDLIST lpPIDL) {
	SHFILEINFO sfi;
	memset(&sfi, 0, sizeof(SHFILEINFO));
	SHGetFileInfo((LPCTSTR)lpPIDL, 0, &sfi, sizeof(sfi), SHGFI_PIDL | SHGFI_SYSICONINDEX | SHGFI_SMALLICON);
	return sfi.iIcon; 
}

int CWtlFileTreeCtrl::GetSelIconIndex(const CUTL_BUFFER sFilename) {
	// Retreive the icon index for a specified file/folder
	SHFILEINFO sfi;

	ZeroMemory(&sfi, sizeof(SHFILEINFO));
	if(SHGetFileInfo(sFilename.GetSafe(), 0, &sfi, sizeof(SHFILEINFO), SHGFI_SYSICONINDEX | SHGFI_OPENICON | SHGFI_SMALLICON) == 0)
		return -1;
	return sfi.iIcon;
}

int CWtlFileTreeCtrl::GetSelIconIndex(LPITEMIDLIST lpPIDL) {
	SHFILEINFO sfi;
	memset(&sfi, 0, sizeof(SHFILEINFO));
	SHGetFileInfo((LPCTSTR)lpPIDL, 0, &sfi, sizeof(sfi), SHGFI_PIDL | SHGFI_SYSICONINDEX | SHGFI_SMALLICON | SHGFI_OPENICON);
	return sfi.iIcon; 
}

void CWtlFileTreeCtrl::SetRootFolder(const tstring sPath) {
	int nLength = (int)sPath.size();
	if (nLength) {
		if (sPath[ nLength - 1 ] == _T('\\'))
			m_sRootFolder = sPath.substr(0, nLength - 1);
	}
	else
		m_sRootFolder = sPath;

	if(IsWindow())
		OnViewRefresh();
}

HTREEITEM CWtlFileTreeCtrl::InsertTreeItem(LPCTSTR sFile, LPCTSTR sPath, HTREEITEM hParent, bool isFolder, LPCTSTR desc) {
	// Retreive the icon indexes for the specified file/folder
	CUTL_BUFFER fullPath(sPath);

	if (isFolder && fullPath[fullPath.Len() - 1] != _T('\\')) fullPath += _T("\\");

	// ★リモートドライブ判定（すでに追加済みの IsRemoteDrivePath を利用）
	const bool isRemote = IsRemoteDrivePath(fullPath.GetSafe());

	int nIconIndex = -1;
	int nSelIconIndex = -1;

	if (!isFolder && !m_useSystemIcons) {
		if (m_nDefaultLeaveIcon == -1) 
			m_nDefaultLeaveIcon = GetIconIndex(fullPath);
		
		nIconIndex    = m_nDefaultLeaveIcon; 
		nSelIconIndex = m_nDefaultLeaveIcon;
	}
	else {
		nIconIndex		= GetIconIndex(fullPath); 

		// ★ここが“選択アイコン同一化”
		if (isRemote && m_remoteSameSelectedIcon)
			nSelIconIndex = nIconIndex;
		else
			nSelIconIndex = GetSelIconIndex(fullPath);
	}

	if( nIconIndex == -1 || nSelIconIndex == -1 ) {
		ATLTRACE( _T("Failed in call to SHGetFileInfo for %s, GetLastError:%d\n"), sPath, ::GetLastError() );
		return NULL;
	}

	//Add the actual item
	CUTL_BUFFER displayString;

	displayString = (sFile != _T("")) ? sFile : ((desc != NULL) ? desc : sPath);
	
	TV_INSERTSTRUCT tvis;

	ZeroMemory( &tvis, sizeof(TV_INSERTSTRUCT) );
	tvis.hParent				= hParent;
	tvis.hInsertAfter			= TVI_LAST;
	tvis.item.mask				= TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_TEXT | TVIF_PARAM;
	tvis.item.pszText			= (LPTSTR)displayString.GetSafe();
	tvis.item.cChildren			= isFolder;
	tvis.item.iImage			= nIconIndex;
	tvis.item.iSelectedImage	= nSelIconIndex;

	CCustomItemInfo* pCii = new CCustomItemInfo(displayString.GetSafe(), fullPath.GetSafe(), isFolder ? CCustomItemInfo::FOLDER : CCustomItemInfo::FILE, NULL);
	tvis.item.lParam			= (LPARAM)pCii;

	HTREEITEM hItem = InsertItem(&tvis);

	// 既存の「ネットワークドライブではオーバーレイを無効化」
	if (!(isRemote && m_remoteDisableOverlays))
	{
		int iOverlayImage;
		if (iOverlayImage = GetOverlayIcon(sPath, isFolder))
			SetItemState(hItem, INDEXTOOVERLAYMASK(iOverlayImage), TVIS_OVERLAYMASK);
	}

	return hItem;
}

int CWtlFileTreeCtrl::GetOverlayIcon(LPCTSTR sPath, bool isFolder) {
	SHFILEINFO		sfi	= {0};
	DWORD_PTR		dResp = NULL;

	if (isFolder) {
		dResp = SHGetFileInfo(sPath, 0, &sfi, sizeof(SHFILEINFO), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_OVERLAYINDEX);
		if (UTL_strlen(sPath) < 4) {
			::DestroyIcon(sfi.hIcon);
			dResp = SHGetFileInfo(sPath, FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(SHFILEINFO), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_OVERLAYINDEX | SHGFI_USEFILEATTRIBUTES);
		}
	}
	else
		dResp = SHGetFileInfo(sPath, FILE_ATTRIBUTE_NORMAL, &sfi, sizeof(SHFILEINFO), SHGFI_ICON | SHGFI_SMALLICON | SHGFI_OVERLAYINDEX | SHGFI_USEFILEATTRIBUTES);

	::DestroyIcon(sfi.hIcon);
	return dResp != NULL ? sfi.iIcon >> 24 : 0;
}

HTREEITEM CWtlFileTreeCtrl::InsertTreeNetworkItem(HTREEITEM hParent, LPCTSTR sFQPath, CCustomItemInfo* pCii) {
	// Retreive the icon indexes for the specified file/folder
	// It's so slow we are not doing it
	//int nIconIndex		= GetIconIndex(sFQPath);
	//int nSelIconIndex	= GetSelIconIndex(sFQPath);

	if (m_nNetworkIcon == -1 && m_nNetworkSelIcon == -1) {
		m_nNetworkIcon = 0xFFFF;
		m_nNetworkSelIcon = m_nNetworkIcon;

		LPITEMIDLIST lpNNPidl;

		if (SUCCEEDED(SHGetSpecialFolderLocation(NULL, CSIDL_NETWORK, &lpNNPidl))) {
			m_nNetworkIcon = GetIconIndex(lpNNPidl);
			m_nNetworkSelIcon = GetSelIconIndex(lpNNPidl);

			//Free up the pidl now that we are finished with it
			m_pMalloc->Free(lpNNPidl);
		}
	}

	TV_INSERTSTRUCT tvis;

	ZeroMemory( &tvis, sizeof(TV_INSERTSTRUCT) );
	tvis.hParent				= hParent;
	tvis.hInsertAfter			= TVI_LAST;
	tvis.item.mask				= TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_TEXT | TVIF_PARAM;
	tvis.item.pszText			= (LPTSTR)pCii->getDisplayString();
	tvis.item.iImage			= m_nNetworkIcon;
	tvis.item.iSelectedImage	= m_nNetworkSelIcon;
	tvis.item.cChildren			= true;
	tvis.item.lParam			= (LPARAM)pCii;

	HTREEITEM hItem = InsertItem(&tvis);
	return hItem;
}

void CWtlFileTreeCtrl::GetDriveLabel(const CUTL_BUFFER& bufDrive, CUTL_BUFFER& bufDriveLabel) {
	USES_CONVERSION;

	//Let's start with the drive letter
	bufDriveLabel = _T("?");

	//Try to find the item directory using ParseDisplayName
	LPITEMIDLIST lpItem;

	HRESULT hr = m_pShellFolder->ParseDisplayName(NULL, NULL, T2W((LPTSTR) (LPCTSTR)bufDrive.GetSafe()), NULL, &lpItem, NULL);
	if (SUCCEEDED(hr)) {
		SHFILEINFO sfi;
		if (SHGetFileInfo((LPCTSTR)lpItem, 0, &sfi, sizeof(sfi), SHGFI_PIDL | SHGFI_DISPLAYNAME))
			bufDriveLabel = sfi.szDisplayName;

		//Free the pidl now that we are finished with it
		m_pMalloc->Free(lpItem);
	}

	// If the label has the unit name at the end, put it at the beginning
	bufDriveLabel.Trim();
	if (bufDriveLabel[bufDriveLabel.Len() - 1] == ')' && bufDriveLabel[bufDriveLabel.Len() - 4] == '(') {
		CUTL_BUFFER temp, temp2;
		UINT		found;

		temp2.NCopy(bufDriveLabel.GetSafe(), bufDriveLabel.Len() - 4);
		temp2.Trim();
		if (temp2[temp2.Len() - 1] == ')' && temp2.Find(' ', found)) {
			CUTL_BUFFER temp3, temp4, temp5;

			temp3.NCopy(&temp2[0], found);
			temp4.NCopy(&temp2[found + 2], temp2.Len() - found);
			temp4[temp4.Len() - 1] = _T('\0'); 

			temp5.Sf(_T("%s\\%s"), temp4.GetSafe(), temp3.GetSafe());
			temp2 = temp5;
		}

		temp.Sf(_T("%s %s"), &bufDriveLabel[bufDriveLabel.Len() - 4], temp2.GetSafe());
		bufDriveLabel = temp;
	}

}

void CWtlFileTreeCtrl::DisplayDrives(HTREEITEM hParent) {
	CWaitCursor c;

	// Enumerate the drive letters and add them to the tree control
	DWORD dwDrives = GetLogicalDrives();
	DWORD dwMask = 1;
	
	TCHAR DriveLetter[2] = { ' ', _T('\0') };
	tstring sDrive;
	
	for(int i = 0; i < 32; i++ ) {
		if( dwDrives & dwMask ) {
			DriveLetter[0] = i + _T('A');
			sDrive = DriveLetter;
			sDrive += _T(":\\");

			if( sDrive == _T("A:\\") || sDrive == _T("B:\\") ){}
			else {
				CUTL_BUFFER volumenName(256), driveName, finalName;

				driveName = sDrive.c_str();
				GetDriveLabel(driveName, volumenName);

				InsertTreeItem(_T(""), sDrive.c_str(), hParent, true, volumenName.GetSafe());
			}
		}
		dwMask <<= 1;
	}
}

void CWtlFileTreeCtrl::DisplayPath(LPCTSTR folder, HTREEITEM parentItem) {
	CWaitCursor c;

	// Folders and files under buf
	CUTL_BUFFER buf(folder);
	if (buf[buf.Len() - 1] != _T('\\')) buf += _T("\\");
	CUTL_PATH   iterator(buf.GetSafe());
	CUTL_PATH   folderIt(buf.GetSafe()); 

	std::vector<tItemList>	vFolderList;
	std::vector<tItemList>	vFilesList;
	tItemList				listElement;

	iterator.SetNameExtension(_T("*.*"));
	folderIt.SetNameExtension(_T("*.*"));

	BOOL        bIterating; 
	CUTL_BUFFER fileName, folderName, msg;
	UINT        found;

	/////////////////////////////////////////////////////////////////////////////////////////////////
	// First add folders
	bIterating = folderIt.FindFirst(_A_SUBDIR);
	while(bIterating) {
		folderName = (LPCTSTR)folderIt;

		if (folderName[folderName.Len() - 1] == _T('\\')) folderName[folderName.Len() - 1] = _T('\0');
		folderName.Reverse();
		folderName.Find(_T("\\"), found);
		folderName[found] = _T('\0');
		folderName.Reverse();

		listElement.name		= folderName.GetSafe();
		listElement.iterator	= (LPCTSTR)folderIt;

		vFolderList.push_back(listElement);
		bIterating = folderIt.FindNext();
	}

	// sort folders data before inserting it: we don't need to do this with NTFS systems
	QuickSortItems(&vFolderList, 0, (INT)vFolderList.size() - 1);


	// ★ 追加：大量挿入中は描画停止
	SetRedraw(FALSE);

	for (size_t i = 0; i < vFolderList.size(); i++) 
		InsertTreeItem((LPTSTR)vFolderList[i].name.GetSafe(), (LPCTSTR)(LPTSTR)vFolderList[i].iterator, parentItem, true);

	/////////////////////////////////////////////////////////////////////////////////////////////////
	// Now add files
	bIterating = iterator.FindFirst(_A_NORMAL | _A_ARCH | _A_HIDDEN | _A_SYSTEM | _A_RDONLY);
	while(bIterating) {
		iterator.GetNameExtension(fileName);

		listElement.name		= fileName.GetSafe();
		listElement.iterator	= (LPCTSTR)iterator;

		vFilesList.push_back(listElement);
		bIterating = iterator.FindNext();
   }

	// sort files data before inserting it: we don't need to do this with NTFS systems
	QuickSortItems(&vFilesList, 0, (INT)vFilesList.size() - 1);
	for (size_t j = 0; j < vFilesList.size(); j++) 
		InsertTreeItem((LPTSTR)vFilesList[j].name.GetSafe(), (LPCTSTR)(LPTSTR)vFilesList[j].iterator, parentItem, false);

	// ★ 追加：描画再開
	SetRedraw(TRUE);
	Invalidate();
	UpdateWindow();
}

void CWtlFileTreeCtrl::QuickSortItems(std::vector<tItemList>* vList, INT d, INT h) {
	INT			i		= 0;
	INT			j		= 0;
	tstring	str		= _T("");

	/* return on empty list */
	if (d > h || d < 0)
		return;

	i = h;
	j = d;

	str = (*vList)[((INT) ((d+h) / 2))].name;
	do {
		while (_tcsicmp((*vList)[j].name.GetSafe(), str.c_str()) < 0) j++;
		while (_tcsicmp((*vList)[i].name.GetSafe(), str.c_str()) > 0) i--;

		if ( i >= j )
		{
			if ( i != j )
			{
				tItemList buf = (*vList)[i];
				(*vList)[i] = (*vList)[j];
				(*vList)[j] = buf;
			}
			i--;
			j++;
		}
	} while (j <= i);

	if (d < i) QuickSortItems(vList, d, i);
	if (j < h) QuickSortItems(vList, j, h);
}

HTREEITEM CWtlFileTreeCtrl::FindSibling(HTREEITEM hParent, const tstring sItem) {
	HTREEITEM hChild = GetChildItem(hParent);
	TCHAR sFound[ _MAX_PATH ];
	while( hChild )
	{
		GetItemText(hChild, sFound, _MAX_PATH );
		if( CompareByFilenameNoCase( sItem, sFound ) == 0 )
			return hChild;
		hChild = GetNextItem( hChild, TVGN_NEXT );
	}
	return NULL;
}

HTREEITEM CWtlFileTreeCtrl::SetSelectedPath(const tstring sPath, BOOL bExpanded) {
	tstring sSearch = sPath;
	
	int nSearchLength = (int)sSearch.size();
	if( nSearchLength == 0 )
	{
		ATLTRACE( _T("Cannot select a empty path\n") );
		return NULL;
	}

	// Remove trailing "\" from the path
	if( nSearchLength > 3 && sSearch[ nSearchLength - 1 ] == _T('\\'))
    sSearch = sSearch.substr( 0, nSearchLength - 1 );
  
	// Remove initial part of path if the root folder is setup
	int nRootLength = (int)m_sRootFolder.size();
	if( nRootLength )
	{
		if( sSearch.find( m_sRootFolder ) != 0 )
		{
			ATLTRACE( _T("Could not select the path %s as the root has been configued as %s\n"), sPath, m_sRootFolder );
			return NULL;
		}
		sSearch = sSearch.substr( sSearch.size() - 1 - nRootLength );
	}

	if( sSearch == _T("") )
		return NULL;
	
	HTREEITEM hItemFound = TVI_ROOT;
	int nFound = (int)sSearch.find( _T('\\') );
	BOOL bDriveMatch = TRUE;
	if( m_sRootFolder != _T("") )
		bDriveMatch = FALSE;
	
	tstring sMatch = _T("");
	while( nFound != -1 )
	{
		if( bDriveMatch )
		{
			sMatch = sSearch.substr( 0, nFound + 1 );
			bDriveMatch = FALSE;
		}
		else
			sMatch = sSearch.substr( 0, nFound );
		hItemFound = FindSibling( hItemFound, sMatch );
		if ( hItemFound == NULL )
			break;
		else
			Expand(hItemFound, TVE_EXPAND);

		sSearch = sSearch.substr( sSearch.size() - nFound - 1 );
		nFound = (int)sSearch.find( _T('\\') );
	}

	// The last item 
	if( hItemFound )
	{
		if(sSearch.size())
			hItemFound = FindSibling( hItemFound, sSearch );

		SelectItem(hItemFound);

		if(bExpanded)
			Expand(hItemFound, TVE_EXPAND);
	}

	return hItemFound;
}

BOOL CWtlFileTreeCtrl::OnPopulateTree(UINT uMsg, WPARAM wParam, LPARAM lParam, BOOL& bHandled) {
	// attach the image list to the tree control
	SetImageList(*(m_SysImageList.GetImageList()), TVSIL_NORMAL);
	// Force a refresh
	OnViewRefresh();
	// Expand 'My Computer' and 'Favorites' by default
	Expand(m_hMyComputerRoot, TVE_EXPAND);
	Expand(m_hMyFavoritesRoot, TVE_EXPAND);

	// Load context state fropm last session
	LoadState();
	return 0;
}

BOOL CWtlFileTreeCtrl::PreTranslateMessage(MSG* pMsg) {
   if(pMsg->message == WM_KEYDOWN) {
      if(GetEditControl() && 
         (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_DELETE || pMsg->wParam == VK_ESCAPE|| GetKeyState(VK_CONTROL))
        ) {
         ::TranslateMessage(pMsg);
         ::DispatchMessage(pMsg);
         return TRUE;                            // DO NOT process further
      }
   }
   return FALSE;
}

BOOL CWtlFileTreeCtrl::onDeleteItem(int idCtrl, LPNMHDR pnmh, BOOL& bHandled) {
	try {
		NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pnmh;

		bHandled = TRUE;
		CCustomItemInfo* cii = (CCustomItemInfo*)pNMTreeView->itemOld.lParam;

		// Let's free the memory
		delete cii;
	}
	catch (...) {
		systemMessage(_T("Error at CWtlFileTreeCtrl::onDeleteItem."));
	}
	return 0;
}

BOOL CWtlFileTreeCtrl::OnItemClick(int idCtrl, LPNMHDR pnmh, BOOL& bHandled) {
	try {
		bHandled = TRUE;
	}
	catch (...) {
		systemMessage(_T("Error at CWtlFileTreeCtrl::OnItemClick."));
	}
	return 0;
}

BOOL CWtlFileTreeCtrl::OnSelChanged(int idCtrl, LPNMHDR pnmh, BOOL& bHandled) {
	try {
		NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pnmh;

		CCustomItemInfo* cii = (CCustomItemInfo*)pNMTreeView->itemNew.lParam;

		if (cii != NULL) {
			CUTL_PATH	fullPath(cii->getTag());
			CUTL_BUFFER folderName;

			if (fullPath[0] == '\\' && fullPath[1] == _T('\\')) {
				CUTL_BUFFER tempBuf(cii->getTag());
				UINT lastSlash;

				tempBuf.ReverseFind(_T('\\'), lastSlash);

				if (lastSlash > 1)
					folderName.NCopy(tempBuf, lastSlash);
				else
					folderName = tempBuf;
			}
			else
				fullPath.GetDriveDirectory(folderName);

      int itemType = cii->getType();

      if ((itemType==CCustomItemInfo::FOLDER || itemType==CCustomItemInfo::FILE) && folderName[folderName.Len() - 1] != _T('\\')) 
        folderName += _T("\\");
			m_ownerDockingDlgInterface->UpdateWindowTitle(folderName.GetSafe());
		}
		bHandled = TRUE;
	}
	catch (...) {
		systemMessage(_T("Error at CWtlFileTreeCtrl::OnSelChanged."));
	}
	return 0;
}

BOOL CWtlFileTreeCtrl::OnLButtonDblClick(int idCtrl, LPNMHDR pnmh, BOOL& bHandled) {
	HTREEITEM	currItem = GetSelectedItem();
	CUTL_BUFFER bufPath(GetItemTag(currItem));

	bHandled = FALSE; // Let's the message move on
	// If it is a file let's open it, nothing to do now if it's a folder, a root or the network
	if (GetItemType(currItem) == CCustomItemInfo::FILE) 
		::SendMessage(m_nppHandle, WM_DOOPEN, 0, (LPARAM)bufPath.GetSafe());

	return 0;	
}

BOOL CWtlFileTreeCtrl::OnItemExpanding(int idCtrl, LPNMHDR pnmh, BOOL& bHandled) {
	NM_TREEVIEW* pNMTreeView = (NM_TREEVIEW*)pnmh;

	bHandled = TRUE;
	SelectItem(pNMTreeView->itemNew.hItem);

	if(pNMTreeView->action == TVE_EXPAND) { 
		// Add the new items to the tree if it does not have any child items already
		if(!GetChildItem(pNMTreeView->itemNew.hItem)) {
			if (m_hMyComputerRoot != NULL && pNMTreeView->itemNew.hItem == m_hMyComputerRoot)
				DisplayDrives(m_hMyComputerRoot);
			else if (pNMTreeView->itemNew.hItem == m_hNetworkRoot || GetItemType(pNMTreeView->itemNew.hItem) == CCustomItemInfo::NETWORK)
				EnumNetwork(pNMTreeView->itemNew.hItem);
			else if (pNMTreeView->itemNew.hItem == m_hMyFavoritesRoot)
				LoadFavorites();
			else
				DisplayPath(GetItemTag(pNMTreeView->itemNew.hItem), pNMTreeView->itemNew.hItem);
		}
	}
	else { // Remove all the items currently under hParent
		HTREEITEM hChild = GetChildItem(pNMTreeView->itemNew.hItem);

		while(hChild) {
			DeleteItem(hChild);
			hChild = GetChildItem(pNMTreeView->itemNew.hItem);
		}

		// Restore the collapsed state (plus sign)
		TVITEM       it;

		it.mask           = TVIF_HANDLE | TVIF_CHILDREN | TVIF_STATE;
		it.stateMask	  =	TVIS_EXPANDED;
		it.state		  =	~TVIS_EXPANDED;
		it.hItem          = pNMTreeView->itemNew.hItem;
		it.cChildren      = TRUE;
		SetItem(&it);
	}
	return 0;
}

// this functions determines which version of IContextMenu is avaibale for those objects (always the highest one)
// and returns that interface
BOOL CWtlFileTreeCtrl::GetContextMenu (void ** ppContextMenu, int & iMenuType) {
	*ppContextMenu = NULL;
	LPCONTEXTMENU icm1 = NULL;
	
	// first we retrieve the normal IContextMenu interface (every object should have it)
	m_psfFolder->GetUIObjectOf (NULL, m_nItems, (LPCITEMIDLIST *) m_pidlArray, IID_IContextMenu, NULL, (void**) &icm1);

	if (icm1)
	{	// since we got an IContextMenu interface we can now obtain the higher version interfaces via that
		if (icm1->QueryInterface (IID_IContextMenu3, ppContextMenu) == NOERROR)
			iMenuType = 3;
		else if (icm1->QueryInterface (IID_IContextMenu2, ppContextMenu) == NOERROR)
			iMenuType = 2;

		if (*ppContextMenu) 
			icm1->Release(); // we can now release version 1 interface, cause we got a higher one
		else 
		{	
			iMenuType = 1;
			*ppContextMenu = icm1;	// since no higher versions were found
		}							// redirect ppContextMenu to version 1 interface
	}
	else
		return (FALSE);	// something went wrong
	
	return (TRUE); // success
}

BOOL CWtlFileTreeCtrl::DefaultReflectionHandler(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam, LRESULT& lResult) {
	try {
		switch (uMsg) 
		{
			case WM_KEYUP:
				if (wParam == VK_TAB || wParam == VK_ESCAPE) 
					::SendMessage(m_nppScintilla, WM_SETFOCUS, (WPARAM)hWnd, 0L); // Give the focus to notepad++
				else if (wParam == VK_RETURN) {
					BOOL bHandled;

					OnLButtonDblClick(IDC_TREECTRL, NULL, bHandled);
				}
				break;

			case WM_CONTEXTMENU:
				{
					BOOL bHandled;

					OnRClickItem(0, NULL, bHandled, TRUE);
				}
				break;

			default:
				break;
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::LoadFavorites"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return FALSE;
}

///////////////////////////////////////////////////////////////////////////////////////////////////
// New favorites folder name input dialog proc
///////////////////////////////////////////////////////////////////////////////////////////////////
BOOL CALLBACK FavoritesFolderNameDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
	static CWtlFileTreeCtrl* ownerDlg;
	
	try {
		switch(message)
		{
			case WM_INITDIALOG:
				{
					// Asign owner
					ownerDlg = (CWtlFileTreeCtrl*)lParam;

					CCustomItemInfo* pCurrentCii = ownerDlg->GetItemCustomInfo(ownerDlg->GetSelectedItem());
					::SetWindowText(::GetDlgItem(hDlg, IDC_EDIT_NAME), (LPTSTR)pCurrentCii->getDisplayString());
					::SendMessage(::GetDlgItem(hDlg, IDC_EDIT_NAME), EM_SETSEL, 0, -1);
					::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_NAME));

					// Place the dialog
					RECT rc, rcDlg;
					POINT upperMiddle;

					::GetWindowRect(::GetDesktopWindow(), &rc);
					::GetWindowRect(hDlg, &rcDlg);

					upperMiddle.x = rc.left + ((rc.right - rc.left) / 2);
					upperMiddle.y = rc.top + ((rc.bottom - rc.top) / 4);

					int x = upperMiddle.x - ((rcDlg.right - rcDlg.left) / 2);
					int y = upperMiddle.y - ((rcDlg.bottom - rcDlg.top) / 2);

					::SetWindowPos(hDlg, HWND_TOP, x, y, rcDlg.right - rcDlg.left, rcDlg.bottom - rcDlg.top, SWP_SHOWWINDOW);
				}
				break;

			case WM_COMMAND:
				{	
					if(LOWORD(wParam) == IDCANCEL) {
						::EndDialog(hDlg, 0);
						return TRUE;
					}
					
					if (LOWORD(wParam) == IDOK) {
						CUTL_BUFFER favoriteFolderName(255);

						::GetWindowText(::GetDlgItem(hDlg, IDC_EDIT_NAME), (LPTSTR)favoriteFolderName.GetSafe(), 254);

						HTREEITEM hCurrentItem = ownerDlg->GetSelectedItem();
						CCustomItemInfo* pCurrentCii = ownerDlg->GetItemCustomInfo(hCurrentItem);

						if (ownerDlg->GetParentItem(hCurrentItem) == ownerDlg->GetMyFavoritesRoot()) {
							pCurrentCii->setDisplayString(favoriteFolderName.GetSafe());
							ownerDlg->SetItemText(hCurrentItem, favoriteFolderName.GetSafe());
						}
						else {
							CCustomItemInfo* pCii = new CCustomItemInfo(favoriteFolderName.GetSafe(), pCurrentCii->getTag(), CCustomItemInfo::FAVORITE, NULL);

							TV_INSERTSTRUCT tvis;

							ZeroMemory(&tvis, sizeof(TV_INSERTSTRUCT));
							tvis.hParent				= ownerDlg->GetMyFavoritesRoot();
							tvis.hInsertAfter			= TVI_LAST;
							tvis.item.mask				= TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_TEXT | TVIF_PARAM;
							tvis.item.pszText			= (LPTSTR)pCii->getDisplayString();
							tvis.item.iImage			= ownerDlg->GetIconIndex(pCii->getTag());
							tvis.item.iSelectedImage	= ownerDlg->GetSelIconIndex(pCii->getTag());
							tvis.item.cChildren			= true;
							tvis.item.lParam			= (LPARAM)pCii;

							HTREEITEM hItem = ownerDlg->InsertItem(&tvis);
							ownerDlg->EnsureVisible(hItem);
							ownerDlg->SelectItem(hItem);
						}

						ownerDlg->SaveFavorites(); // Let's save it
						::EndDialog(hDlg, 1);
						return TRUE;
					}
				}
				break;

			default:
				break;
		}
	}
	catch (...) {
		systemMessageEx(_T("Error en SearchInputDlg::SearchInFilesInputDlgProc"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return FALSE;
}


// WtlFileTreeCtrl_Favorites.cpp : favorites and persisted state

#include "stdafx.h"
#include "lightExplorerDlg.h"
#include "WtlFileTreeCtrl.h"
#include "Notepad_plus_msgs.h"
#include "sysMsg.h"

void CWtlFileTreeCtrl::AddEditFavoriteFolderName() {
	try {
		// Let's get a tag for this item thru a dialog
		DialogBoxParam(_AtlBaseModule.GetModuleInstance(), 
						(LPCTSTR)IDD_FAVORITES_FOLDER_NAME, 
						m_hWnd, 
						(DLGPROC)FavoritesFolderNameDlgProc,
						(LPARAM)this);
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::AddEditFavoriteFolderName."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::RemoveFromFavorites() {
	HTREEITEM hCurrentItem = GetSelectedItem();

	SelectItem(GetParentItem(hCurrentItem));
	DeleteItem(hCurrentItem);
	SaveFavorites(); // Let's save it
}


void CWtlFileTreeCtrl::SaveFavorites() {
	CUT2_INI confIni(m_iniFilePath.GetSafe());

	// Delete the favorites section
	confIni.Delete(_T("Favorites"));

	// Get whatever is under favorites and save it
	HTREEITEM hFavorite = GetChildItem(m_hMyFavoritesRoot);
	while(hFavorite) {
		CCustomItemInfo* pCii = GetItemCustomInfo(hFavorite);

		confIni.Write(_T("Favorites"), pCii->getDisplayString(), pCii->getTag());
		hFavorite = GetNextItem(hFavorite, TVGN_NEXT);
	}
}

void CWtlFileTreeCtrl::LoadFavorites() {
	try {
		CUT2_INI confIni(m_iniFilePath.GetSafe());
		CUT2_INI confRead(m_iniFilePath.GetSafe());

		// Read the favorites section and add items to m_hMyFavoritesRoot
		LPCTSTR entry;
		int i = 0;
      
		confIni.LoadEntries(_T("Favorites"));

		while (!!(entry = confIni.GetEntry(i++))) {
			CUTL_BUFFER itemTag = confRead.LoadStr(_T("Favorites"), entry);

			CCustomItemInfo* pCii = new CCustomItemInfo(UTL_Null(entry), itemTag.GetSafe(), CCustomItemInfo::FAVORITE, NULL);

			TV_INSERTSTRUCT tvis;

			ZeroMemory( &tvis, sizeof(TV_INSERTSTRUCT) );
			tvis.hParent				= m_hMyFavoritesRoot;
			tvis.hInsertAfter			= TVI_LAST;
			tvis.item.mask				= TVIF_CHILDREN | TVIF_IMAGE | TVIF_SELECTEDIMAGE | TVIF_TEXT | TVIF_PARAM;
			tvis.item.pszText			= (LPTSTR)UTL_Null(entry);
			tvis.item.iImage			= GetIconIndex(pCii->getTag());
			tvis.item.iSelectedImage	= GetSelIconIndex(pCii->getTag());
			tvis.item.cChildren			= true;
			tvis.item.lParam			= (LPARAM)pCii;

			HTREEITEM hItem = InsertItem(&tvis);
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::LoadFavorites"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::LoadState() {
	try {
		CUT2_INI	confIni(m_iniFilePath);
		CUTL_BUFFER	startContext;
		HTREEITEM	hCurrItem = NULL, hCurrTemp;

		if (!confIni.LoadInt(_T("startContext"), _T("loadOnStartup"), 1)) return;

		startContext.Sf(_T("#%s;"), confIni.LoadStr(_T("startContext"), _T("currItem"), _T("")));

		CUTL_PARSE startContextParse(startContext.GetSafe(), NULL, _T('#'));

		startContextParse.NextToken();

		for (UINT i = 1; i <= startContextParse.NumArgs(); i++) {
			hCurrItem = GetNextItem(hCurrItem, TVGN_CHILD);

			while (true){
				if (!UTL_strcmp(GetItemTag(hCurrItem), startContextParse.StrArg(i))) {
					EnsureVisible(hCurrItem);

					if (GetItemType(hCurrItem) == CCustomItemInfo::FILE || i == startContextParse.NumArgs()) 
						SelectItem(hCurrItem);
					else 
						Expand(hCurrItem, TVE_EXPAND);

					break;
				}

				hCurrTemp = GetNextItem(hCurrItem, TVGN_NEXT);
				if (hCurrTemp == NULL) break;
				hCurrItem = hCurrTemp;
			}
		}

		//if (hCurrItem != NULL) EnsureVisible(hCurrItem);
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::SaveState"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::SaveState() {
	try {
		HTREEITEM	currItem = GetSelectedItem(), currParent, tempItem; 
		CUTL_BUFFER	pathToSave, tempBuf, tempBuf2;
		CUT2_INI	confIni(m_iniFilePath);

		confIni.Delete(_T("startContext"), _T("currItem"));

		if (currItem == NULL) return;

		currParent = currItem;

		while (currParent) {
			CCustomItemInfo* pCii = (CCustomItemInfo*)GetItemData(currParent);
			
			if (pCii == NULL) break;
			tempBuf = pCii->getTag();

			pathToSave = tempBuf2.Sf(_T("%s%s%s"), 
										tempBuf.GetSafe(), 
										pathToSave.Len() ? _T(",") : _T(""), 
										pathToSave.GetSafe());

			tempItem = GetParentItem(currParent);
			if (tempItem == NULL) break;
			currParent = tempItem;
		}

		confIni.Write(_T("startContext"), _T("currItem"), pathToSave.GetSafe());
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::SaveState"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

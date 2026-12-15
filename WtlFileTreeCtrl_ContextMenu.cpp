// WtlFileTreeCtrl_ContextMenu.cpp : right-click context menu

#include "stdafx.h"
#include "lightExplorerDlg.h"
#include "WtlFileTreeCtrl.h"
#include "Notepad_plus_msgs.h"
#include "sysMsg.h"

#define MIN_ID 1
#define MAX_ID 10000

BOOL CWtlFileTreeCtrl::OnRClickItem(int idCtrl, LPNMHDR pnmh, BOOL& bHandled, BOOL byKeyboard) {
	try {
		POINT		screenPoint, clientPoint;
		UINT		uFlags;
		HMENU		hStandardMenu = NULL;
		CUT2_INI	confIni(m_iniFilePath);
		bool		enableSynchronizeOption = false;
		bool		leftItemIsLocalResource = false;

		bool		initialLoadOnStartup = confIni.LoadInt(_T("startContext"), _T("loadOnStartup"), 1) ? true : false;

		// common pointer to IContextMenu and higher version interface
		LPCONTEXTMENU pContextMenu = NULL;

		bHandled = TRUE;

		if (byKeyboard) {
			CRect rect;

			if (!GetItemRect(GetSelectedItem(), &rect, TRUE)) return 0;

			clientPoint.x = rect.right - 4;
			clientPoint.y = rect.bottom - 4;

			screenPoint = clientPoint;

			::ClientToScreen(m_hWnd, &screenPoint);
		}
		else {
			::GetCursorPos(&screenPoint);

			clientPoint = screenPoint;

			// The rClick was over a tree item 
			ScreenToClient(&clientPoint);
		}

		// Decide wether to show the SYNCHRONIZE option menu
		TCHAR	path[MAX_PATH];

		::SendMessage(m_nppHandle, WM_GET_FULLCURRENTPATH, 0, (LPARAM)path);
		
		enableSynchronizeOption = (path[1] == ':') ? true : false;

		HTREEITEM hHitItem = HitTest(clientPoint, &uFlags);

		if (hHitItem == NULL || (!(TVHT_ONITEMICON & uFlags) && !(TVHT_ONITEMLABEL & uFlags))) {
			MENUITEMINFO mii;

			memset(&mii, 0, sizeof(mii));
			mii.cbSize		= sizeof(mii);
			mii.fMask		= MIIM_STRING | MIIM_DATA | MIIM_STATE | MIIM_ID;

			HMENU hPopupMenu = ::CreatePopupMenu();

			mii.wID			= SYNCHRONIZE_THREE;
			mii.dwTypeData	= _T("Synchronize tree with current document");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= enableSynchronizeOption ? MFS_ENABLED : MFS_DISABLED;

			::InsertMenuItem(hPopupMenu, SYNCHRONIZE, FALSE, &mii);

			mii.wID			= OPEN_FOLDER;
			mii.dwTypeData	= _T("Open folder");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_DISABLED;

			::InsertMenuItem(hPopupMenu, OPEN_FOLDER, FALSE, &mii);

			mii.wID			= OPEN_COMMANDLINE;
			mii.dwTypeData	= _T("Open command line here");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_DISABLED;

			::InsertMenuItem(hPopupMenu, OPEN_COMMANDLINE, FALSE, &mii);
			::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, 0);

			// Load last session tree state on startup
			mii.wID			= LOAD_LAST_SESSION;
			mii.dwTypeData	= _T("Load tree state on startup");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= initialLoadOnStartup ? MFS_ENABLED | MFS_CHECKED : MFS_ENABLED | MFS_UNCHECKED;

			::InsertMenuItem(hPopupMenu, LOAD_LAST_SESSION, FALSE, &mii);

			// Show system icons: this should made the control speedier
			mii.wID			= USE_SYSTEM_ICONS;
			mii.dwTypeData	= _T("Use system icons");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= m_useSystemIcons ? MFS_ENABLED | MFS_CHECKED : MFS_ENABLED | MFS_UNCHECKED;

			::InsertMenuItem(hPopupMenu, USE_SYSTEM_ICONS, FALSE, &mii);

			// Let's open the context menu
			int resp = ::TrackPopupMenu(hPopupMenu, TPM_LEFTALIGN | TPM_RETURNCMD , screenPoint.x, screenPoint.y, 0, m_hWnd, NULL);

			// Free resources
			::DestroyMenu(hPopupMenu);

			switch (resp) 
			{
				case SYNCHRONIZE_THREE:
					SynchronizeTree();
					break;

				case OPEN_FOLDER:
					DoOpenFolder();
					break;

				case OPEN_COMMANDLINE:
					DoOpenCommandLine();
					break;

				case LOAD_LAST_SESSION:
					confIni.Write(_T("startContext"), _T("loadOnStartup"), initialLoadOnStartup ? _T("0") : _T("1"));
					break;

				case USE_SYSTEM_ICONS:
					DoChangeUseSystemIcons();
					break;

				default:
					break;
			}
			return 0; // We leave here
		}

		SelectItem(hHitItem);

		if (!GetParentItem(hHitItem)) return 0;

		int itemType = GetItemType(hHitItem);
		HMENU hPopupMenu;

		// Manage the standard menu
		int			iMenuType = 0;
		CUTL_BUFFER itemTag(GetItemTag(hHitItem));

		SetObjects(GetItemTag(hHitItem));
		
		leftItemIsLocalResource = (itemTag[1] == ':') ? true : false;

		if (m_pidlArray != NULL) {
			hStandardMenu = ::CreateMenu();

			if (!GetContextMenu((void**) &pContextMenu, iMenuType))	throw 0;	// something went wrong

			// Let's fill out our popupmenu 
			pContextMenu->QueryContextMenu(hStandardMenu, ::GetMenuItemCount(hStandardMenu), MIN_ID, MAX_ID, CMF_NORMAL);
		}

		// If it's not a folder, a file or a favorite we don't have context menu
		if (itemType == CCustomItemInfo::FILE || itemType == CCustomItemInfo::FOLDER) {
			// Is it a file?
			bool bIsFile = (GetItemType(hHitItem) == CCustomItemInfo::FILE) ? true : false;

			MENUITEMINFO mii;

			memset(&mii, 0, sizeof(mii));
			mii.cbSize		= sizeof(mii);
			mii.fMask		= MIIM_STRING | MIIM_DATA | MIIM_STATE | MIIM_ID;

			// Open it
			mii.wID			= EXECUTE_FILE;
			mii.dwTypeData	= _T("Open");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= bIsFile ? MFS_ENABLED : MFS_GRAYED;

			hPopupMenu = ::CreatePopupMenu();
			::InsertMenuItem(hPopupMenu, EXECUTE_FILE, FALSE, &mii);

			// Add to favorites folder
			mii.wID			= ADD_TO_FAVORITES;
			mii.dwTypeData	= _T("Add to favorites");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= bIsFile ? MFS_GRAYED : MFS_ENABLED;

			::InsertMenuItem(hPopupMenu, ADD_TO_FAVORITES, FALSE, &mii);

			// Properties
			mii.wID			= GET_PROPERTIES;
			mii.dwTypeData	= _T("Properties");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_ENABLED;

			::InsertMenuItem(hPopupMenu, GET_PROPERTIES, FALSE, &mii);

			CUTL_BUFFER itemTag(GetItemTag(hHitItem));

			// Don't offer to search on root disks
			if (itemTag[itemTag.Len() - 2] != ':') {
				// Search from here
				mii.wID			= SEARCH_FROM_HERE;
				mii.dwTypeData	= _T("Search from here");
				mii.cch			= UTL_strlen(mii.dwTypeData);
				mii.fState		= MFS_ENABLED;

				::InsertMenuItem(hPopupMenu, SEARCH_FROM_HERE, FALSE, &mii);
			}

			// Add 'custom rename' and 'custom delete': only if it is a 'real' folder
			if (itemTag[0] != _T('\\') && itemTag[1] != _T('\\') && itemTag[itemTag.Len() - 2] != _T(':')) {
				// Custom Delete
				mii.wID			= CUSTOM_DELETE;
				mii.dwTypeData	= _T("Delete");
				mii.cch			= UTL_strlen(mii.dwTypeData);
				mii.fState		= MFS_ENABLED;

				::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, 0);
				::InsertMenuItem(hPopupMenu, CUSTOM_DELETE, FALSE, &mii);

				// Custom Rename
				mii.wID			= CUSTOM_RENAME;
				mii.dwTypeData	= _T("Rename");
				mii.cch			= UTL_strlen(mii.dwTypeData);
				mii.fState		= MFS_ENABLED;

				::InsertMenuItem(hPopupMenu, CUSTOM_RENAME, FALSE, &mii);


				if (itemType == CCustomItemInfo::FOLDER) {
					// Custom New folder
					mii.wID			= CUSTOM_NEWFOLDER;
					mii.dwTypeData	= _T("New folder");
					mii.cch			= UTL_strlen(mii.dwTypeData);
					mii.fState		= MFS_ENABLED;

					::InsertMenuItem(hPopupMenu, CUSTOM_NEWFOLDER, FALSE, &mii);
				}
			}
		}
		else if (itemType == CCustomItemInfo::FAVORITE) {
			MENUITEMINFO mii;

			memset(&mii, 0, sizeof(mii));
			mii.cbSize		= sizeof(mii);
			mii.fMask		= MIIM_STRING | MIIM_DATA | MIIM_STATE | MIIM_ID;

			// Remove from favorites folder
			mii.wID			= REMOVE_FROM_FAVORITES;
			mii.dwTypeData	= _T("Remove from favorites");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_ENABLED;

			hPopupMenu = ::CreatePopupMenu();
			::InsertMenuItem(hPopupMenu, REMOVE_FROM_FAVORITES, FALSE, &mii);

			// Change name
			mii.wID			= EDIT_FAVORITE_FOLDER_NAME;
			mii.dwTypeData	= _T("Edit favorite folder name");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_ENABLED;

			::InsertMenuItem(hPopupMenu, EDIT_FAVORITE_FOLDER_NAME, FALSE, &mii);

			// Properties
			mii.wID			= GET_PROPERTIES;
			mii.dwTypeData	= _T("Properties");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_ENABLED;

			::InsertMenuItem(hPopupMenu, GET_PROPERTIES, FALSE, &mii);

			// Search from here
			mii.wID			= SEARCH_FROM_HERE;
			mii.dwTypeData	= _T("Search from here");
			mii.cch			= UTL_strlen(mii.dwTypeData);
			mii.fState		= MFS_ENABLED;

			::InsertMenuItem(hPopupMenu, SEARCH_FROM_HERE, FALSE, &mii);
		}
		else
			return 0;

		if (m_pidlArray != NULL && hStandardMenu != NULL) {
			// Disable cut (25) and copy (26) options from the standard menu
			MENUITEMINFO info = {0};

			info.cbSize = sizeof(MENUITEMINFO);
			for (int i = 0; i < ::GetMenuItemCount(hStandardMenu); i++) {
				info.fMask = MIIM_ID;
				::GetMenuItemInfo(hStandardMenu, i, TRUE, &info);
				if ((info.wID == 25) || (info.wID == 26)) {
					info.fMask	= MIIM_STATE;
					info.fState = MFS_DISABLED;
					::SetMenuItemInfo(hStandardMenu, i, MF_BYPOSITION, &info);
				}
			}
			// Insert the standard menu after a separator
			::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, 0);
			::InsertMenu(hPopupMenu, -1, MF_BYPOSITION | MF_STRING | MF_POPUP, (UINT_PTR)hStandardMenu, _T("Standard Menu"));
		}

		// And last the open last session state menu
		// Load last session tree state on startup
		MENUITEMINFO mii;

		memset(&mii, 0, sizeof(mii));
		mii.cbSize		= sizeof(mii);
		mii.fMask		= MIIM_STRING | MIIM_DATA | MIIM_STATE | MIIM_ID;

		::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, 0);

		mii.wID			= SYNCHRONIZE_THREE;
		mii.dwTypeData	= _T("Synchronize tree with current document");
		mii.cch			= UTL_strlen(mii.dwTypeData);
		mii.fState		= enableSynchronizeOption ? MFS_ENABLED : MFS_DISABLED;

		::InsertMenuItem(hPopupMenu, SYNCHRONIZE, FALSE, &mii);

		mii.wID			= OPEN_FOLDER;
		mii.dwTypeData	= _T("Open folder");
		mii.cch			= UTL_strlen(mii.dwTypeData);
		mii.fState		= itemType == CCustomItemInfo::FOLDER ? MFS_ENABLED : MFS_DISABLED;

		::InsertMenuItem(hPopupMenu, OPEN_FOLDER, FALSE, &mii);

		mii.wID			= OPEN_COMMANDLINE;
		mii.dwTypeData	= _T("Open command line here");
		mii.cch			= UTL_strlen(mii.dwTypeData);
		mii.fState		= (itemType == CCustomItemInfo::FOLDER && leftItemIsLocalResource) ? MFS_ENABLED : MFS_DISABLED;

		::InsertMenuItem(hPopupMenu, OPEN_COMMANDLINE, FALSE, &mii);
		::AppendMenu(hPopupMenu, MF_SEPARATOR, 0, 0);

		mii.wID			= LOAD_LAST_SESSION;
		mii.dwTypeData	= _T("Load tree state on startup");
		mii.cch			= UTL_strlen(mii.dwTypeData);
		mii.fState		= initialLoadOnStartup ? MFS_ENABLED | MFS_CHECKED : MFS_ENABLED | MFS_UNCHECKED;

		::InsertMenuItem(hPopupMenu, LOAD_LAST_SESSION, FALSE, &mii);

		// Here we also show 'Use system icons'
		// Show system icons: this should made the control speedier
		mii.wID			= USE_SYSTEM_ICONS;
		mii.dwTypeData	= _T("Use system icons");
		mii.cch			= UTL_strlen(mii.dwTypeData);
		mii.fState		= m_useSystemIcons ? MFS_ENABLED | MFS_CHECKED : MFS_ENABLED | MFS_UNCHECKED;

		::InsertMenuItem(hPopupMenu, USE_SYSTEM_ICONS, FALSE, &mii);

		// Let's open the context menu
		int resp = ::TrackPopupMenu(hPopupMenu, TPM_LEFTALIGN | TPM_RETURNCMD , screenPoint.x, screenPoint.y, 0, m_hWnd, NULL);

		// Free resources
		::DestroyMenu(hPopupMenu);

		// Free resources
		if (hStandardMenu != NULL) ::DestroyMenu(hStandardMenu);

		// see if returned idCommand belongs to shell menu entries
		if (resp >= MIN_ID && resp <= MAX_ID) {
			InvokeCommand (pContextMenu, resp - MIN_ID);	// execute related command

			// If they deleted the file or folder we delete the tree item
			CUTL_PATH current(GetItemTag(hHitItem));

			if (itemType == CCustomItemInfo::FOLDER) {
				if (!current.DirectoryExists()) DeleteItem(hHitItem);
			}
			else if (itemType == CCustomItemInfo::FILE) {
				if (!current.Exists()) DeleteItem(hHitItem);
			}
		}
		else
		{
			switch (resp) 
			{
				case REMOVE_FROM_FAVORITES:
					RemoveFromFavorites();
					break;
				
				case ADD_TO_FAVORITES:
				case EDIT_FAVORITE_FOLDER_NAME:
					AddEditFavoriteFolderName();
					SaveFavorites(); // ★ダイアログOK/キャンセルに関わらず、現状のFavoritesを保存
					break;

				case GET_PROPERTIES:
					ShowProperties();
					break;

				case SEARCH_FROM_HERE:
					SearchFromHere();
					break;

				case EXECUTE_FILE:
					ExecuteFile();
					break;

				case SYNCHRONIZE_THREE:
					SynchronizeTree();
					break;

				case OPEN_FOLDER:
					DoOpenFolder();
					break;

				case OPEN_COMMANDLINE:
					DoOpenCommandLine();
					break;

				case LOAD_LAST_SESSION:
					confIni.Write(_T("startContext"), _T("loadOnStartup"), initialLoadOnStartup ? _T("0") : _T("1"));
					break;

				case USE_SYSTEM_ICONS:
					DoChangeUseSystemIcons();
					break;

				case CUSTOM_DELETE:
					DoCustomDelete();
					break;

				case CUSTOM_RENAME:
					DoCustomRename();
					break;

				case CUSTOM_NEWFOLDER:
					DoCustomNewFolder();
					break;
			}
		}

		if (m_psfFolder != NULL) {
			m_psfFolder->Release ();
			m_psfFolder = NULL;
		}

		if (m_pidlArray != NULL) {
			FreePIDLArray(m_pidlArray);
			m_pidlArray = NULL;
		}
		if (pContextMenu != NULL) pContextMenu->Release();
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::OnRClickItem."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return 0;
}

// WtlFileTreeCtrl_Commands.cpp : item commands (open, delete, rename, search, properties ...)

#include "stdafx.h"
#include "lightExplorerDlg.h"
#include "WtlFileTreeCtrl.h"
#include "Notepad_plus_msgs.h"
#include "sysMsg.h"

void CWtlFileTreeCtrl::DoOpenCommandLine() {
	try {
		CUTL_PATH   currFullPath(GetSelectedPath());
		CUTL_BUFFER driveDir, parameters, bufTemp;

		parameters.Sf(_T("/E:ON /k pushd \"%s\""), (LPCTSTR)currFullPath); 

		SHELLEXECUTEINFO  si;
		// Preparamos el si
		ZeroMemory(&si, sizeof(si));
		si.cbSize         = sizeof(SHELLEXECUTEINFO);
		si.fMask          = SEE_MASK_INVOKEIDLIST;
		si.hwnd           = NULL;
		si.lpVerb         = _T("open");
		si.lpFile         = _T("cmd.exe");
		si.lpParameters   = parameters.GetSafe(); // driveDir.GetSafe();
		si.lpDirectory    = NULL;
		si.nShow          = SW_SHOWNORMAL;

		if (!ShellExecuteEx(&si)) 
			systemMessage(bufTemp.Sf(_T("Error opening cmd on folder '%s'."), driveDir.GetSafe()));
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoOpenCommandLine."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::DoOpenFolder() {
	try {
		CUTL_PATH   currFullPath(GetSelectedPath());
		CUTL_BUFFER driveDir, bufTemp;

		currFullPath.GetDriveDirectory(driveDir);

		SHELLEXECUTEINFO  si;
		// Preparamos el si
		ZeroMemory(&si, sizeof(si));
		si.cbSize         = sizeof(SHELLEXECUTEINFO);
		si.fMask          = SEE_MASK_INVOKEIDLIST;
		si.hwnd           = NULL;
		si.lpVerb         = _T("open");
		si.lpFile         = driveDir.GetSafe();
		si.lpParameters   = NULL;
		si.lpDirectory    = NULL;
		si.nShow          = SW_SHOWNORMAL;

		if (!ShellExecuteEx(&si)) 
			systemMessage(bufTemp.Sf(_T("Error executing folder'%s'."), driveDir.GetSafe()));
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoOpenFolder."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::DoCustomDelete() {
	try {
		HTREEITEM	hHitItem = GetSelectedItem();
		int			itemType = GetItemType(hHitItem);

		CUTL_PATH	current(GetItemTag(hHitItem));
		CUTL_BUFFER msg;

		msg.Sf(_T("Delete %s '%s'"), itemType == CCustomItemInfo::FOLDER ? _T("folder") : _T("file"), (LPCTSTR)current);
		if (IDNO == ::MessageBox(m_hWnd, msg.GetSafe(), _T("lightExplorer"), MB_YESNO | MB_ICONQUESTION)) return;

		if (itemType == CCustomItemInfo::FOLDER) {
			if (current.RemoveDirectory())
				DeleteItem(hHitItem);
			else 
				systemMessage(msg.Sf(_T("Could not delete folder '%s'"), (LPCTSTR)current));
		}
		else if (itemType == CCustomItemInfo::FILE) {
			if (current.Delete(TRUE))
				DeleteItem(hHitItem);
			else {
				systemMessage(msg.Sf(_T("Could not delete file '%s'"), (LPCTSTR)current));
			}
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoCustomDelete."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

BOOL CALLBACK EditDlgProc(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) {
	static CWtlFileTreeCtrl* ownerDlg;
	try {
		switch(message)
		{
			case WM_INITDIALOG:
				{
					// Asign owner
					ownerDlg = (CWtlFileTreeCtrl*)lParam;

					CUTL_PATH	fullPath(ownerDlg->GetItemTag(ownerDlg->GetSelectedItem()));

					if (ownerDlg->GetActionState() == CWtlFileTreeCtrl::CUSTOM_RENAME_STATE) {
						CUTL_BUFFER message, itemName, temp;
						UINT		found;

						if (ownerDlg->GetItemType(ownerDlg->GetSelectedItem()) == CCustomItemInfo::FILE) {
							fullPath.GetNameExtension(itemName);
							message.Sf(_T("Rename file '%s' as "), itemName.GetSafe());
						}
						else {
							fullPath.GetDirectory(itemName);

							if (itemName.ReverseFind(_T('\\'), found)) {
								temp = &itemName[found + 1];
								itemName = temp;
							}

							message.Sf(_T("Rename folder '%s' as "), itemName.GetSafe());
						}
						
						::SetWindowText(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE), message.GetSafe());
						::SetWindowText(::GetDlgItem(hDlg, IDC_EDIT), ownerDlg->GetItemDisplayString(ownerDlg->GetSelectedItem()));
						::SendMessage(::GetDlgItem(hDlg, IDC_EDIT), CB_SETCURSEL, 0, 0L);
					}
					else if (ownerDlg->GetActionState() == CWtlFileTreeCtrl::CUSTOM_NEWFOLDER_STATE) 
						::SetWindowText(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE), _T("Create a new folder:"));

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

					::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE));
				}
				return TRUE;

			case WM_COMMAND:
				{
					if (LOWORD(wParam) == IDOK) {
						// Let'read the dialog new name
						CUTL_BUFFER newName(MAX_PATH);

						::GetWindowText(::GetDlgItem(hDlg, IDC_EDIT), newName, MAX_PATH - 1);

						if (!newName.Len()) {
							::MessageBox(hDlg, _T("New name cannot be empty ..."), _T("Light Explorer"), MB_OK | MB_ICONSTOP);
							::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE));
							break;
						}

						CUTL_PATH	fullPath(ownerDlg->GetItemTag(ownerDlg->GetSelectedItem()));

						if (ownerDlg->GetActionState() == CWtlFileTreeCtrl::CUSTOM_RENAME_STATE) {
							CUTL_BUFFER message, itemName, temp;
							UINT		found;

							if (ownerDlg->GetItemType(ownerDlg->GetSelectedItem()) == CCustomItemInfo::FILE) {
								CUTL_PATH newPath(fullPath);

								newPath.SetNameExtension(newName.GetSafe());
								if (fullPath.Rename(newPath)) {
									ownerDlg->SetItemText(ownerDlg->GetSelectedItem(), newName.GetSafe());
									ownerDlg->SetItemTag(ownerDlg->GetSelectedItem(), (LPCTSTR)newPath);
									ownerDlg->SetItemDisplayString(ownerDlg->GetSelectedItem(), newName.GetSafe());
								}
								else {
									systemMessage(message.Sf(_T("Unable to rename '%s' as '%s':"), (LPCTSTR)fullPath, (LPCTSTR)newPath));
									::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE));
									::SendMessage(::GetDlgItem(hDlg, IDC_EDIT), CB_SETCURSEL, 0, 0L);
									break;
								}
							}
							else {
								fullPath.GetDirectory(itemName);

								if (itemName.ReverseFind(_T('\\'), found) && found) {
									temp.NCopy(itemName, found);
									temp.Cat(_T("\\"));
									temp.Cat(newName.GetSafe());
								}
								else {
									temp = _T("\\");
									temp += newName.GetSafe();
								}

								CUTL_PATH newPath(fullPath);

								newPath.SetDirectory(temp.GetSafe());

								message.Sf(_T("Rename folder '%s' as '%s'"), (LPCTSTR)fullPath, (LPCTSTR)newPath);

								if (fullPath.Rename(newPath)) {
									ownerDlg->SetItemText(ownerDlg->GetSelectedItem(), newName.GetSafe());
									ownerDlg->SetItemTag(ownerDlg->GetSelectedItem(), (LPCTSTR)newPath);
									ownerDlg->SetItemDisplayString(ownerDlg->GetSelectedItem(), newName.GetSafe());
								}
								else {
									systemMessage(message.Sf(_T("Unable to rename folder '%s' as '%s':"), (LPCTSTR)fullPath, (LPCTSTR)newPath));
									::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE));
									::SendMessage(::GetDlgItem(hDlg, IDC_EDIT), CB_SETCURSEL, 0, 0L);
									break;
								}
							}
						}
						else if (ownerDlg->GetActionState() == CWtlFileTreeCtrl::CUSTOM_NEWFOLDER_STATE) {
							CUTL_PATH	fullPath(ownerDlg->GetItemTag(ownerDlg->GetSelectedItem()));

							if (fullPath.DirectoryExists()) {
								fullPath.AppendDirectory(newName.GetSafe());
								if (fullPath.CreateDirectory()) {
									// Create a new treeitem under current
									HTREEITEM newItem = ownerDlg->InsertTreeItem(newName.GetSafe(), (LPCTSTR)fullPath, ownerDlg->GetSelectedItem(), true);

									ownerDlg->Expand(ownerDlg->GetSelectedItem(), TVE_EXPAND); 
									ownerDlg->EnsureVisible(newItem);
								}
								else {
									CUTL_BUFFER message;

									systemMessage(message.Sf(_T("Unable to create folder '%s':"), (LPCTSTR)fullPath));
									::SetFocus(::GetDlgItem(hDlg, IDC_EDIT_MESSAGE));
									::SendMessage(::GetDlgItem(hDlg, IDC_EDIT), CB_SETCURSEL, 0, 0L);
									break;
								}
							}
						}

					}
					if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL) {
						ownerDlg->SetActionState(CWtlFileTreeCtrl::CUSTOM_NONE_STATE);
						::EndDialog(hDlg, 0);
					}
				}
				break;

			default:
				break;
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at EditDlgProc"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return FALSE;
}

void CWtlFileTreeCtrl::SynchronizeTree() {
	TCHAR	path[MAX_PATH];

	::SendMessage(m_nppHandle, WM_GET_FULLCURRENTPATH, 0, (LPARAM)path);
	
	CUTL_BUFFER currDocBuffer(path);

	if (currDocBuffer[0] == _T('\\'))
		systemMessage(path);
	else {
		UINT found;
		int	 start = 0;
		CUTL_BUFFER result, tempBuf;

		result = GetItemTag(m_hMyComputerRoot);
		result += _T(",");

		while(currDocBuffer.Find(_T("\\"), found, start)) {
			tempBuf.NCopy(&currDocBuffer[0], start = found + 1);
			result += tempBuf.GetSafe();
			result += _T(",");
		}
		result += currDocBuffer.GetSafe();

		// Let's save the result
		CUT2_INI	confIni(m_iniFilePath);

		confIni.Write(_T("startContext"), _T("currItem"), result.GetSafe());

		// And now, let's synchronize
		LoadState();
	}
}

void CWtlFileTreeCtrl::DoCustomNewFolder() {
	try {
		m_actionState = CUSTOM_NEWFOLDER_STATE;

		DialogBoxParam(_AtlBaseModule.GetModuleInstance(), 
						(LPCTSTR)IDD_EDIT_DLG,
						m_hWnd, 
					    (DLGPROC)EditDlgProc, 
						(LPARAM)this);
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoCustomNewFolder."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::DoCustomRename() {
	try {
		m_actionState = CUSTOM_RENAME_STATE;

		DialogBoxParam(_AtlBaseModule.GetModuleInstance(), 
						(LPCTSTR)IDD_EDIT_DLG,
						m_hWnd, 
					    (DLGPROC)EditDlgProc, 
						(LPARAM)this);
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoCustomRename."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::DoChangeUseSystemIcons() {
	try {
		CUT2_INI	confIni(m_iniFilePath);

		m_useSystemIcons = m_useSystemIcons ? false : true;
		confIni.Write(_T("LightExplorer"), _T("useSystemIcons"), m_useSystemIcons ? _T("0") : _T("1"));
		// Save current 
		SaveState();
		// Read current config
		int loadOnStartUp = confIni.LoadInt(_T("startContext"), _T("loadOnStartup"), 1);
		// Change it
		confIni.Write(_T("startContext"), _T("loadOnStartup"), _T("1"));
		// Delete everything
		this->DeleteAllItems();
		// Rebuild all
		PostMessage(WM_POPULATE_TREE);
		// Put back original state
		confIni.Write(_T("startContext"), _T("loadOnStartup"), loadOnStartUp ? _T("1") : _T("0"));
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::DoChangeUseSystemIcons."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::ExecuteFile() {
	try {
		CWaitCursor wc;

		// 'Open' the file
		HTREEITEM hSelItem = GetSelectedItem();

		if (hSelItem == NULL) return;

		SHELLEXECUTEINFO  si;
		// Preparamos el si
		ZeroMemory(&si, sizeof(si));
		si.cbSize         = sizeof(SHELLEXECUTEINFO);
		si.fMask          = SEE_MASK_INVOKEIDLIST;
		si.hwnd           = NULL;
		si.lpVerb         = _T("open");
		si.lpFile         = GetItemTag(hSelItem);
		si.lpParameters   = NULL;
		si.lpDirectory    = NULL;
		si.nShow          = SW_SHOWNORMAL;

		if (!ShellExecuteEx(&si)) {
			CUTL_BUFFER bufTemp;

			systemMessage(bufTemp.Sf(_T("Error executing file'%s'."), GetItemTag(hSelItem)));
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::OpenFile."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

HWND CWtlFileTreeCtrl::LookForSearchInFilesPlugin(HWND hSearchWnd) {
	HWND hTemp;

	try {
		CUTL_BUFFER windowText(256);

		while (hSearchWnd) {
			hTemp = ::GetWindow(hSearchWnd, GW_CHILD);

			if (hTemp) {
				if (hTemp = LookForSearchInFilesPlugin(hTemp)) return hTemp;
			}

			::GetWindowText(hSearchWnd, windowText.data, 255);
			if (windowText == "Search in Files")
				return hSearchWnd; // SUCCESS!
			
			hSearchWnd = ::GetWindow(hSearchWnd, GW_HWNDNEXT);
		}
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::LookForSearchInFilesPlugin."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return hSearchWnd;
}

void CWtlFileTreeCtrl::SearchFromHere() {
	try {
		CWaitCursor wc;

		// See if there is the "Search in Files" window
		HTREEITEM hSelItem = GetSelectedItem();

		if (hSelItem == NULL) return;

		// We search for 'Search in Files' window
		HWND hProp = LookForSearchInFilesPlugin(::GetWindow(m_nppHandle, GW_CHILD));

		CUTL_PATH fullPath(GetItemTag(hSelItem));
		CUTL_BUFFER driveDir, tempBuf, extension;

		if (fullPath[0] == _T('\\') && fullPath[1] == _T('\\')) {
			if (GetItemType(hSelItem) == CCustomItemInfo::FOLDER) {
				driveDir	= fullPath;
				tempBuf		= _T("");
			}
			else {
				UINT lastSlash;

				tempBuf = GetItemTag(hSelItem);
				tempBuf.ReverseFind(_T('\\'), lastSlash);

				if (lastSlash > 1) {
					driveDir.NCopy(tempBuf, lastSlash);

					tempBuf.ReverseFind('.', lastSlash);
					tempBuf.Copy(&fullPath[lastSlash + 1]); 
				}
				else {
					driveDir	= tempBuf;
					tempBuf		= _T("");
				}
			}
		}
		else {
			fullPath.GetDriveDirectory(driveDir);
			fullPath.GetExtension(tempBuf);
		}

		if (tempBuf == _T("")) 
			extension = _T("*.*");
		else
			extension.Sf(_T("*.%s"), tempBuf.GetSafe());

		if (hProp != NULL)  
			::SendMessage(hProp, WM_PG_LAUNCH_SEARCHINFILESDLG, (WPARAM)extension.GetSafe(), (LPARAM)driveDir.GetSafe());
		else 
			::SendMessage(m_nppHandle, WM_LAUNCH_FINDINFILESDLG, (WPARAM)driveDir.GetSafe(), (LPARAM)extension.GetSafe());
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::SearchFromHere."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}

void CWtlFileTreeCtrl::ShowProperties() {
	try {
		CWaitCursor wc;

		CUTL_BUFFER bufPath(GetItemTag(GetSelectedItem()));

		SHELLEXECUTEINFO sei;

		ZeroMemory(&sei,sizeof(sei));
		sei.cbSize = sizeof(sei);
		sei.lpFile = bufPath.GetSafe();
		sei.lpVerb = _T("properties");
		sei.fMask  = SEE_MASK_INVOKEIDLIST;

		ShellExecuteEx(&sei); 
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::ShowProperties."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
}


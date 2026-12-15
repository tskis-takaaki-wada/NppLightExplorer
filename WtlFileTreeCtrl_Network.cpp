// WtlFileTreeCtrl_Network.cpp : network neighborhood enumeration

#include "stdafx.h"
#include "lightExplorerDlg.h"
#include "WtlFileTreeCtrl.h"
#include "Notepad_plus_msgs.h"
#include "sysMsg.h"

#include <winnetwk.h>

bool CWtlFileTreeCtrl::EnumNetwork(HTREEITEM hParent) {
	//What will be the return value from this function
	bool bGotChildren = false;

	try {
		//Check if the item already has a network resource and use it.
		NETRESOURCE* pNetResource =	GetNetworkResource(GetSelectedItem());

		//Setup for the network enumeration
		HANDLE hEnum;      
		DWORD dwResult = WNetOpenEnum(pNetResource ? RESOURCE_GLOBALNET : RESOURCE_CONTEXT, 
										RESOURCETYPE_DISK, 0, pNetResource ? pNetResource : NULL, &hEnum);

		//Was the read sucessful
		if (dwResult != NO_ERROR) {
			systemMessageEx(_T("CWtlFileTreeCtrl::enumNetwork, Cannot enumerate network drives."), _T("WtlFileTreeCtrl.cpp"), __LINE__);
			return bGotChildren;
		} 

		//Do the network enumeration
		DWORD cbBuffer			= 16384;
		BOOL bNeedMoreMemory	= TRUE;
		BOOL bSuccess			= FALSE;
		LPNETRESOURCE lpnrDrv	= NULL;
		DWORD cEntries			= 0;      

		while (bNeedMoreMemory && !bSuccess) {
			//Allocate the memory and enumerate
  			lpnrDrv = reinterpret_cast<LPNETRESOURCE>(new BYTE[cbBuffer]);
			cEntries = 0xFFFFFFFF;
			dwResult = WNetEnumResource(hEnum, &cEntries, lpnrDrv, &cbBuffer);

			if (dwResult == ERROR_MORE_DATA) {            
				//Free up the heap memory we have used
				delete [] lpnrDrv;      

				cbBuffer *= 2;
			}
			else if (dwResult == NO_ERROR)
				bSuccess = TRUE;
			else
				bNeedMoreMemory = FALSE;
		}

		// Enumeration successful?
		if (bSuccess) {
			// Scan the results
			for (DWORD i=0; i < cEntries; i++) {
				CUTL_BUFFER sNameRemote = lpnrDrv[i].lpRemoteName, tempBuf, sFQPath, sRelativePath;

				if (!sNameRemote.Len()) sNameRemote = lpnrDrv[i].lpComment;

				//Remove leading back slashes 
				tempBuf = sNameRemote.GetSafe();

				if (sNameRemote.Len() > 0 && sNameRemote[0] == _T('\\')) tempBuf = &sNameRemote[1];
				sNameRemote = tempBuf.GetSafe();
				if (sNameRemote.Len() > 0 && sNameRemote[0] == _T('\\')) tempBuf = &sNameRemote[1];
				sNameRemote = tempBuf.GetSafe();
				
				// Setup the item data for the new item
				NETRESOURCE* pNetResource = new NETRESOURCE;

				memset(pNetResource, 0, sizeof(NETRESOURCE));

				*pNetResource = lpnrDrv[i];

				// The responsable for deleting these buffers is ~CCustomItemInfo
				if (lpnrDrv[i].lpLocalName) pNetResource->lpLocalName	= _tcsdup(lpnrDrv[i].lpLocalName);
				if (lpnrDrv[i].lpRemoteName) pNetResource->lpRemoteName	= _tcsdup(lpnrDrv[i].lpRemoteName);
				if (lpnrDrv[i].lpComment) pNetResource->lpComment		= _tcsdup(lpnrDrv[i].lpComment);
				if (lpnrDrv[i].lpProvider) pNetResource->lpProvider	= _tcsdup(lpnrDrv[i].lpProvider);

				sFQPath = (lpnrDrv[i].lpRemoteName) ? lpnrDrv[i].lpRemoteName : sNameRemote;
				sRelativePath = sNameRemote;

				//Display a share and the appropiate icon
				if (lpnrDrv[i].dwDisplayType == RESOURCEDISPLAYTYPE_SHARE) {
					sNameRemote = _T("\\\\");
					sNameRemote += sRelativePath.GetSafe();

					//Display only the share name
					UINT nPos;
					
					if (sRelativePath.Find(_T("\\"), nPos)) {
						tempBuf.Copy(&sRelativePath[nPos + 1]);
						sRelativePath = tempBuf;
					}

					// Add the item into the control
					CCustomItemInfo* pCii = new CCustomItemInfo(sRelativePath.GetSafe(), sNameRemote.GetSafe(), CCustomItemInfo::FOLDER, NULL);
					InsertTreeNetworkItem(hParent, sFQPath.GetSafe(), pCii);
					delete pNetResource;
				}
				else if (lpnrDrv[i].dwDisplayType == RESOURCEDISPLAYTYPE_SERVER) {
					sNameRemote = _T("\\\\");
					sNameRemote += sRelativePath.GetSafe();

					// Add the item into the control
					CCustomItemInfo* pCii = new CCustomItemInfo(sRelativePath.GetSafe(), sNameRemote.GetSafe(), CCustomItemInfo::NETWORK, pNetResource);
					InsertTreeNetworkItem(hParent, sFQPath.GetSafe(), pCii);
				}
				else {
					// Add the item into the control
					CCustomItemInfo* pCii = new CCustomItemInfo(sRelativePath.GetSafe(), sNameRemote.GetSafe(), CCustomItemInfo::NETWORK, pNetResource);
					InsertTreeNetworkItem(hParent, sFQPath.GetSafe(), pCii);
				}
				bGotChildren = TRUE;
			}
		}
		else {
			CUTL_BUFFER err;

			systemMessageEx(err.Sf(_T("CWtlFileTreeCtrl::EnumNetwork: cannot complete network drive enumeration, Error:%d."), dwResult), _T("WtlFileTreeCtrl.cpp"), __LINE__);
		}

		//Clean up the enumeration handle
		WNetCloseEnum(hEnum);   

		//Free up the heap memory we have used
		delete [] lpnrDrv;      

		//Return whether or not we added any items
		return bGotChildren;
	}
	catch (...) {
		systemMessageEx(_T("Error at CWtlFileTreeCtrl::enumNetwork"), _T("WtlFileTreeCtrl.cpp"), __LINE__);
	}
	return bGotChildren;
}

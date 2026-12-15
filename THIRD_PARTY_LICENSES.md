# サードパーティのライセンス

このリポジトリには、次のサードパーティ製のソースが含まれています。
本体（プラグインのコード）のライセンスは [LICENSE](LICENSE)（GNU GPL v2 以降）です。

## WTL (Windows Template Library) 8.0 — wtl80/

`wtl80/` 以下のヘッダは、次の表記のとおり Microsoft Permissive License (Ms-PL) で提供されています。

```
Windows Template Library - WTL version 8.0
Copyright (C) Microsoft Corporation. All rights reserved.

This file is a part of the Windows Template Library.
The use and distribution terms for this software are covered by the
Microsoft Permissive License (Ms-PL) which can be found in the file
Ms-PL.txt at the root of this distribution.
```

Ms-PL の全文（SPDX 配布のテキスト）:

```
Microsoft Public License (Ms-PL)

This license governs use of the accompanying software. If you use the software, you accept this license. If you do not accept the license, do not use the software.

1.  Definitions
The terms "reproduce," "reproduction," "derivative works," and "distribution" have the same meaning here as under U.S. copyright law. A "contribution" is the original software, or any additions or changes to the software. A "contributor" is any person that distributes its contribution under this license. "Licensed patents" are a contributor's patent claims that read directly on its contribution.

2.  Grant of Rights
     (A) Copyright Grant- Subject to the terms of this license, including the license conditions and limitations in section 3, each contributor grants you a non-exclusive, worldwide, royalty-free copyright license to reproduce its contribution, prepare derivative works of its contribution, and distribute its contribution or any derivative works that you create.

     (B) Patent Grant- Subject to the terms of this license, including the license conditions and limitations in section 3, each contributor grants you a non-exclusive, worldwide, royalty-free license under its licensed patents to make, have made, use, sell, offer for sale, import, and/or otherwise dispose of its contribution in the software or derivative works of the contribution in the software.

3.  Conditions and Limitations
     (A) No Trademark License- This license does not grant you rights to use any contributors' name, logo, or trademarks.

     (B) If you bring a patent claim against any contributor over patents that you claim are infringed by the software, your patent license from such contributor to the software ends automatically.

     (C) If you distribute any portion of the software, you must retain all copyright, patent, trademark, and attribution notices that are present in the software.

     (D) If you distribute any portion of the software in source code form, you may do so only under this license by including a complete copy of this license with your distribution. If you distribute any portion of the software in compiled or object code form, you may only do so under a license that complies with this license.

     (E) The software is licensed "as-is." You bear the risk of using it. The contributors give no express warranties, guarantees, or conditions. You may have additional consumer rights under your local laws which this license cannot change. To the extent permitted under your local laws, the contributors exclude the implied warranties of merchantability, fitness for a particular purpose and non-infringement.
```

## Scintilla — Scintilla.h

`Scintilla.h` のヘッダには「Copyright 1998-2003 by Neil Hodgson <neilh@scintilla.org>」と、
条件は `License.txt` に記載とあります。以下は scintilla.org で公開されているライセンス文（現行版）です。

```
License for Lexilla, Scintilla, and SciTE

Copyright 1998-2021 by Neil Hodgson <neilh@scintilla.org>

All Rights Reserved

Permission to use, copy, modify, and distribute this software and its
documentation for any purpose and without fee is hereby granted,
provided that the above copyright notice appear in all copies and that
both that copyright notice and this permission notice appear in
supporting documentation.

NEIL HODGSON DISCLAIMS ALL WARRANTIES WITH REGARD TO THIS
SOFTWARE, INCLUDING ALL IMPLIED WARRANTIES OF MERCHANTABILITY
AND FITNESS, IN NO EVENT SHALL NEIL HODGSON BE LIABLE FOR ANY
SPECIAL, INDIRECT OR CONSEQUENTIAL DAMAGES OR ANY DAMAGES
WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER
TORTIOUS ACTION, ARISING OUT OF OR IN CONNECTION WITH THE USE
OR PERFORMANCE OF THIS SOFTWARE.
```

## Notepad++ 由来のソース

`DockingFeature/`、`HelpDlg/`、`SysMsg.*`、`Notepad_plus_msgs.h`、`PluginInterface.h`、`NppLightExplorer.cpp` などは、
Notepad++（Copyright (C) 2003 Don HO）のプラグインひな形が元で、各ファイルのヘッダに
GNU General Public License（バージョン2、またはそれ以降）の条件が記載されています。

## ライセンスが明記されていないソース

次のソースには、利用許諾の記載がありません。公開・再配布の前に、元の入手先や作者に条件を確認してください。

- `WtlFileTreeCtrl.cpp` / `WtlFileTreeCtrl.h` と、`WtlFileTreeCtrl_*.cpp`（分割後の各ファイル）:
  Copyright (c) 2003 by iLYA Solnyshkin. All rights reserved.（Jose J Sanjosé による改変あり）
- `utils.h` / `utils*.cpp`: 著作権・ライセンスの表記なし

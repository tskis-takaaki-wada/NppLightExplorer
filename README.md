# NppLightExplorer (Light Explorer)

Notepad++ 用の軽量ファイルエクスプローラープラグインです（C++ / WTL、Unicode 版）。
Notepad++ のドッキングパネルにエクスプローラー風のファイルツリーを表示します。

現在のバージョンは **3.0** です。

このリポジトリは、SourceForge の npp-plugins プロジェクトで公開されている
[LightExplorer 2.0 UNICODE](https://sourceforge.net/projects/npp-plugins/files/LightExplorer/LightExplorer%202.0%20UNICODE/)
のソース（`LightExplorer_2_0_src.zip`）を基にしています。

## 主な機能

- ドライブ、特殊フォルダ、ネットワーク、お気に入りをツリー表示
- ファイル・フォルダの名前順ソート表示
- 前回のツリーの状態を保存し、起動時に復元（`Load the tree on startup`）
- システムアイコンの使用・不使用の切り替え（`Use system icons`）
- 現在開いているファイルの位置をツリーで表示（`Synchronize tree with ...`）
- 右クリックメニューからの操作
  - 開く、実行
  - フォルダを開く、その場でコマンドプロンプトを開く
  - 新規フォルダ、名前の変更、削除
  - プロパティの表示
  - お気に入りへの追加・名前の編集・削除
  - `Search from here`（そのフォルダから Find in Files を開く。SearchInFiles プラグインがあればそちらを呼び出す）
- ESC / TAB キーで Notepad++ のエディタにフォーカスを戻す

## 使い方

プラグインメニューに次の項目が追加されます。

| 項目 | 内容 |
|---|---|
| Light Explorer | パネルの表示・非表示を切り替え（`Alt + A`） |
| Help ... | ヘルプダイアログを表示 |

設定とお気に入りは、プラグインと同じ場所の `LightExplorer.ini` に保存されます。

## ビルド

Visual Studio 2026（プラットフォームツールセット v145）でビルドします。

```
msbuild NppLightExplorer.sln /p:Configuration=Release /p:Platform=x64
```

- 構成は `Debug` / `Release`、プラットフォームは `Win32` / `x64` です。
- 出力先は `plugins\LightExplorer.dll` です（`plugins/` は Git の管理対象外です）。
- 配布用の DLL（Release ビルド）は、`dist\win32\` と `dist\x64\` に置いてあります。
  次のスクリプトで、Win32 版と x64 版を再ビルドして `dist\` を更新できます（機種の検証付き）。

  ```
  powershell -ExecutionPolicy Bypass -File scripts\build-dist.ps1
  ```

  リンカーに `/Brepro` を指定しているため、同じソースからは同じ DLL が作られます。
  ソースを変更したときに実行して、`dist\` の変更をコミットしてください。
- 中間ファイルは `tmp\` に出力されます。
- Notepad++ のバージョンに合わせて、Win32 と x64 のどちらかを選んでください。

## ソース構成

| パス | 内容 |
|---|---|
| `NppLightExplorer.cpp` | プラグインのエントリポイント |
| `DockingFeature/` | ドッキングダイアログ、リソース（`lightExplorer.rc`） |
| `HelpDlg/` | ヘルプダイアログ |
| `WtlFileTreeCtrl.cpp` | ファイルツリーコントロール本体（ツリー構築、アイコン、イベント処理） |
| `WtlFileTreeCtrl_ContextMenu.cpp` | 右クリックメニュー |
| `WtlFileTreeCtrl_Commands.cpp` | 削除、リネーム、検索などのコマンド |
| `WtlFileTreeCtrl_Shell.cpp` | シェルオブジェクト、PIDL の処理 |
| `WtlFileTreeCtrl_Favorites.cpp` | お気に入り、状態の保存・読込 |
| `WtlFileTreeCtrl_Network.cpp` | ネットワークの列挙 |
| `utils*.cpp` / `utils.h` | 汎用ユーティリティ（文字列バッファ、パス、INI、日付、パーサ） |
| `wtl80/` | WTL ヘッダ |

## 変更履歴

### 3.0（2.0 UNICODE からの変更）

- ビルド環境を Visual Studio 2026（v145）に更新し、ANSI 構成を削除（Debug / Release × Win32 / x64 のみ）
- 不要ファイルを削除（CVS のメタデータ、旧ビルド定義、IDE の生成物、未使用ソース）
- `utils.cpp` をクラス単位に、`WtlFileTreeCtrl.cpp` を機能単位のファイルに分割
- `.gitignore` を追加

機能の追加や変更はありません。

## 作者・ライセンス

- 元のプラグイン: Jose Javier Sanjosé
- ファイルツリーコントロール: Copyright (c) 2003 iLYA Solnyshkin
- Unicode 対応: Jugoslav Dujic
- プラグインのひな形: Notepad++（Don HO）

本体は GNU General Public License バージョン2、またはそれ以降のバージョンの条件で提供されます。
全文は [LICENSE](LICENSE) を参照してください。

同梱している WTL（Ms-PL）と Scintilla のライセンスは [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) にあります。

### 注意

`WtlFileTreeCtrl.*` と `utils*` には、利用許諾の記載がありません。
公開・再配布の前に、元の入手先や作者に条件を確認してください。詳細は [THIRD_PARTY_LICENSES.md](THIRD_PARTY_LICENSES.md) にあります。

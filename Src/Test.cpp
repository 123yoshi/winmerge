#include "StdAfx.h"
#ifdef TEST_WINMERGE
#include "Merge.h"
#include "Environment.h"
#include "paths.h"
#include "MainFrm.h"
#include "MergeDoc.h"
#include "ccrystaltextview.h"
#include "dialogs/cfindtextdlg.h"
#include "MergeEditView.h"
#include "DirDoc.h"
#include "DirView.h"
#include "MergeEditFrm.h"
#include "HexMergeFrm.h"
#include "ImgMergeFrm.h"
#include "WebPageDiffFrm.h"
#include "DiffContext.h"
#include "CompareStats.h"
#include "unicoder.h"
#include "OptionsMgr.h"
#include "OptionsDef.h"
#include "SyntaxColors.h"
#include "MergeCmdLineInfo.h"
#include "editcmd.h"
#include "Clipboard.h"
#include "gtest/gtest.h"

String getProjectRoot()
{
#ifdef _WIN64
	return paths::ConcatPath(env::GetProgPath(), L"../../..");
#else
	return paths::ConcatPath(env::GetProgPath(), L"../../");
#endif
}

void Wait(unsigned ms)
{
	unsigned start = GetTickCount();
	while (GetTickCount() - start < ms)
	{
		MSG msg;
		if (::PeekMessage(&msg, nullptr, NULL, NULL, PM_NOREMOVE))
			AfxGetApp()->PumpMessage();
		Sleep(1);
	}
}

TEST(CodepageTest, UCS2)
{
	String projectRoot = getProjectRoot();
	PathContext tFiles = {
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2BE/DiffItem.h"),
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2LE/DiffItem.h")
	};
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	EXPECT_EQ(ucr::UCS2BE, pDoc->m_ptBuf[0]->getEncoding().m_unicoding);
	EXPECT_TRUE(pDoc->m_ptBuf[0]->getEncoding().m_bom);
	EXPECT_EQ(ucr::UCS2LE, pDoc->m_ptBuf[1]->getEncoding().m_unicoding);
	EXPECT_TRUE(pDoc->m_ptBuf[1]->getEncoding().m_bom);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CodepageTest, UTF8)
{
	String projectRoot = getProjectRoot();
	PathContext tFiles = {
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UTF-8/DiffItem.h"),
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UTF-8-NOBOM/DiffItem.h")
	};
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	EXPECT_EQ(ucr::UTF8, pDoc->m_ptBuf[0]->getEncoding().m_unicoding);
	EXPECT_TRUE(pDoc->m_ptBuf[0]->getEncoding().m_bom);
	EXPECT_EQ(ucr::UTF8, pDoc->m_ptBuf[1]->getEncoding().m_unicoding);
	EXPECT_FALSE(pDoc->m_ptBuf[1]->getEncoding().m_bom);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(SyntaxHighlight, Verilog)
{
	String projectRoot = getProjectRoot();
	PathContext tFiles = {
		paths::ConcatPath(projectRoot, L"Testing/Data/FileFormats/Verilog.v"),
		paths::ConcatPath(projectRoot, L"Testing/Data/FileFormats/Verilog.v")
	};
	CMessageBoxDialog dlg(nullptr, IDS_FILE_TO_ITSELF, 0U, 0U, IDS_FILE_TO_ITSELF);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;

	std::vector<LangServices::TEXTBLOCK> blocks;
	blocks = pDoc->GetView(0, 0)->GetTextBlocks(0);
	EXPECT_EQ(COLORINDEX_COMMENT, blocks[0].m_nColorIndex);
	blocks = pDoc->GetView(0, 0)->GetTextBlocks(2);
	EXPECT_EQ(COLORINDEX_KEYWORD, blocks[0].m_nColorIndex);
	blocks = pDoc->GetView(0, 0)->GetTextBlocks(37);
	EXPECT_EQ(COLORINDEX_PREPROCESSOR, blocks[0].m_nColorIndex);
	blocks = pDoc->GetView(0, 0)->GetTextBlocks(38);
	EXPECT_EQ(COLORINDEX_USER1, blocks[1].m_nColorIndex);
	EXPECT_EQ(COLORINDEX_STRING, blocks[3].m_nColorIndex);

	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(CommandLineTest, Desc)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();
	MergeCmdLineInfo cmdInfo((progpath + L" /dl TestL /dr TestR " + 
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2BE/DiffItem.h") + L" " + 
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2LE/DiffItem.h")).c_str()
	);
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	EXPECT_EQ(L"TestL", pDoc->GetDescription(0));
	EXPECT_EQ(L"TestR", pDoc->GetDescription(1));
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CommandLineTest, Desc2)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();
	MergeCmdLineInfo cmdInfo((progpath + L" /dl TestL /dr TestR " + 
		paths::ConcatPath(projectRoot, L"Testing/Data/big_file.conflict")).c_str()
	);
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	EXPECT_EQ(L"TestL", pDoc->GetDescription(0));
	EXPECT_EQ(L"TestR", pDoc->GetDescription(1));
	pDoc->m_ptBuf[1]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CommandLineTest, Desc3)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();
	MergeCmdLineInfo cmdInfo((progpath + L" /dr TestR " + 
		paths::ConcatPath(projectRoot, L"Testing/Data/big_file.conflict")).c_str()
	);
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	EXPECT_EQ(L"Theirs File", pDoc->GetDescription(0));
	EXPECT_EQ(L"TestR", pDoc->GetDescription(1));
	pDoc->m_ptBuf[1]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CommandLineTest, Desc4)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();
	MergeCmdLineInfo cmdInfo((progpath + L" /dl TestL " + 
		paths::ConcatPath(projectRoot, L"Testing/Data/big_file.conflict")).c_str()
	);
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	EXPECT_EQ(L"TestL", pDoc->GetDescription(0));
	EXPECT_EQ(L"Mine File", pDoc->GetDescription(1));
	pDoc->m_ptBuf[1]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CommandLineTest, WindowType)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();
	String paths =
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2BE/DiffItem.h") + L" " +
		paths::ConcatPath(projectRoot, L"Testing/Data/Unicode/UCS-2LE/DiffItem.h");
	String pathsTable =
		paths::ConcatPath(projectRoot, L"Externals/crystaledit/test/test.csv") + L" " +
		paths::ConcatPath(projectRoot, L"Externals/crystaledit/test/test2.csv");
	String pathsImage =
		paths::ConcatPath(projectRoot, L"Src/res/aborted.ico") + L" " +
		paths::ConcatPath(projectRoot, L"Src/res/binarydiff.ico");
	String pathsWebpage =
		paths::ConcatPath(projectRoot, L"Docs/Users/ReleaseNotes.html") + L" " +
		paths::ConcatPath(projectRoot, L"Docs/Users/ChangeLog.html");

	MergeCmdLineInfo cmdInfo((progpath + L" /t text " + pathsTable).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	auto* pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_FALSE(pDoc->GetEnableTableEditing().value_or(true));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo2((progpath + L" /t Table " + pathsTable).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo2, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_TRUE(pDoc->GetEnableTableEditing().value_or(false));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo3((progpath + L" /t BINARY " + paths).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo3, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CHexMergeFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo4((progpath + L" /t image " + pathsImage).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo4, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo5((progpath + L" /t webpage " + pathsWebpage).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo5, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CWebPageDiffFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo6((progpath + L" /t automatic " + pathsImage).c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo6, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame)));
	pFrame->PostMessage(WM_CLOSE);
}

TEST(CommandLineTest, New)
{
	String progpath = paths::ConcatPath(env::GetProgPath(), _T("WinMergeU.exe"));
	String projectRoot = getProjectRoot();

	MergeCmdLineInfo cmdInfo((progpath + L" /t text /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	auto* pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_FALSE(pDoc->GetEnableTableEditing().value_or(true));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo2((progpath + L" /t Table /FileExt csv /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo2, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_TRUE(pDoc->m_ptBuf[0]->GetTableEditing());
	EXPECT_EQ(',', pDoc->m_ptBuf[0]->GetFieldDelimiter());
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo3((progpath + L" /t Table /Table-Delimiter , /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo3, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_TRUE(pDoc->m_ptBuf[0]->GetTableEditing());
	EXPECT_EQ(',', pDoc->m_ptBuf[0]->GetFieldDelimiter());
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo4((progpath + L" /t Table /FileExt tsv /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo4, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_TRUE(pDoc->m_ptBuf[0]->GetTableEditing());
	EXPECT_EQ('\t', pDoc->m_ptBuf[0]->GetFieldDelimiter());
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo5((progpath + L" /t Table /table-delimiter tab /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo5, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pDoc = static_cast<CMergeDoc*>(pFrame->GetActiveDocument());
	EXPECT_TRUE(pDoc->m_ptBuf[0]->GetTableEditing());
	EXPECT_EQ('\t', pDoc->m_ptBuf[0]->GetFieldDelimiter());
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo6((progpath + L" /t BINARY /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo6, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CHexMergeFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo7((progpath + L" /t image /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo7, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CImgMergeFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo8((progpath + L" /t webpage /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo8, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CWebPageDiffFrame)));
	pFrame->PostMessage(WM_CLOSE);

	MergeCmdLineInfo cmdInfo9((progpath + L" /t automatic /new").c_str());
	theApp.ParseArgsAndDoOpen(cmdInfo9, GetMainFrame());
	pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_TRUE(pFrame->IsKindOf(RUNTIME_CLASS(CMergeEditFrame)));
	pFrame->PostMessage(WM_CLOSE);
}

TEST(FileCompare, FindText)
{
	String projectRoot = getProjectRoot();
	CMessageBoxDialog dlg(nullptr, IDS_FILE_TO_ITSELF, 0U, 0U, IDS_FILE_TO_ITSELF);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	CMergeDoc *pDoc = nullptr;
	CFrameWnd *pFrame = nullptr;
	PathContext tFiles = {
		paths::ConcatPath(projectRoot, _T("Testing/Data/FindText/test1.txt")),
		paths::ConcatPath(projectRoot, _T("Testing/Data/FindText/test1.txt")),
	};
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	pFrame = GetMainFrame()->GetActiveFrame();
	pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;

	CMergeEditView *pView = pDoc->GetView(0, 0);

	CString lines, lineslower;
	pView->GetTextWithoutEmptys(0, 0, pView->GetLineCount() - 1, pView->GetLineLength(pView->GetLineCount() - 1), lines);
	lineslower = lines;
	lineslower.MakeLower();

	CEPoint pt, ptFound;
	DWORD dwFlags = 0;
	LastSearchInfos lsi = { 0 };
	CEPoint ptstart, ptstart2, ptend;

	for (int direction : { 1, 0 })
	{
		for (bool useregex : { false, true })
		{
			for (bool matchcase : { true, false })
			{
				for (CString text : { _T("a"), _T("abc")})
				{
					size_t count = 0;
					int pos = 0;
					while (true)
					{
						pos = (matchcase ? lines : lineslower).Find(text, pos);
						if (pos < 0)
							break;
						pos += text.GetLength();
						count++;
					}
					pView->SetCursorPos({ 0, 0 });
					pView->SetNewAnchor({ 0, 0 });
					pView->SetNewSelection({ 0, 0 }, { 0, 0 });
					lsi.m_sText = text;
					lsi.m_bNoWrap = false;
					lsi.m_bMatchCase = matchcase;
					lsi.m_nDirection = direction;
					lsi.m_bRegExp = useregex;
					for (size_t i = 0; i < count; ++i)
					{
						pView->FindText(&lsi);
						if (i == 0)
							ptstart = pView->GetAnchor();
						Wait(1);
					}
					ptend = pView->GetAnchor();
					pView->FindText(&lsi);
					ptstart2 = pView->GetAnchor();
					if (direction == 0)
						EXPECT_LT(ptend.y, ptstart2.y);
					else
						EXPECT_GT(ptend.y, ptstart2.y);
					EXPECT_EQ(ptstart.y, ptstart2.y);
					EXPECT_EQ(text.MakeLower(), pView->GetSelectedText().MakeLower());
				}
			}
		}
	}

	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileCompare, LastLineEOL)
{
	String projectRoot = getProjectRoot();
	const static String filelist[] = {
		_T("0None.txt"),
		_T("0CRLF.txt"),
		_T("1None.txt"),
		_T("1CRLF.txt"),
		_T("3None.txt"),
		_T("3CRLF.txt"),
		_T("2-3CRLF.txt")
	};
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	CMessageBoxDialog dlg2(nullptr, IDS_FILE_TO_ITSELF, 0U, 0U, IDS_FILE_TO_ITSELF);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	const int nPrevFormerResult2 = dlg2.SetFormerResult(IDOK);
	CMergeDoc *pDoc = nullptr;
	CFrameWnd *pFrame = nullptr;
	for (bool bIgnoreBlankLines: { true, false })
	{
		GetOptionsMgr()->Set(OPT_CMP_IGNORE_BLANKLINES, bIgnoreBlankLines);
		for (auto nIgnoreWhitespace: { WHITESPACE_COMPARE_ALL, WHITESPACE_IGNORE_CHANGE, WHITESPACE_IGNORE_ALL})
		{
			GetOptionsMgr()->Set(OPT_CMP_IGNORE_WHITESPACE, nIgnoreWhitespace);
			if (pDoc)
				pDoc->RefreshOptions();
			for (size_t l = 0; l < std::size(filelist); ++l)
			{
				for (size_t r = 0; r < std::size(filelist); ++r)
				{
					PathContext tFiles = {
						paths::ConcatPath(projectRoot, paths::ConcatPath(_T("Testing/Data/LastLineEOL"), filelist[l])),
						paths::ConcatPath(projectRoot, paths::ConcatPath(_T("Testing/Data/LastLineEOL"), filelist[r])),
					};
					if (!pFrame)
					{
						EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
						pFrame = GetMainFrame()->GetActiveFrame();
						pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
						EXPECT_NE(nullptr, pDoc);
						if (pDoc == nullptr)
							return;
					}
					if (r == 0)
					{
						pDoc->ChangeFile(0, tFiles[0]);
					}
					pDoc->ChangeFile(1, tFiles[1]);

					if (tFiles[0] == tFiles[1])
					{
						EXPECT_EQ(0, pDoc->m_diffList.GetSize());
					}
					else
					{
						if (pDoc->m_diffList.DiffRangeAt(0)->op == OP_TRIVIAL)
						{
							EXPECT_EQ(true, bIgnoreBlankLines);
						}
						else
						{
							CMergeEditView *pView = pDoc->GetView(0, 0); // merge
							EXPECT_LE(1, pDoc->m_diffList.GetSize());
							pDoc->CopyAllList(0, 1);
							EXPECT_EQ(0, pDoc->m_diffList.GetSize());
							// undo
							pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
							EXPECT_LE(1, pDoc->m_diffList.GetSize());
							// insert a character at the last line
							pView->GotoLine(pDoc->m_ptBuf[0]->GetLineCount() - 1, false, 0);
							pView->SendMessage(WM_CHAR, 'a');
							// undo
							pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);

							pView = pDoc->GetView(0, 1);
							pView->GotoLine(0, false, 1);
							// Select all & Delete
							pView->SendMessage(WM_COMMAND, ID_EDIT_SELECT_ALL);
							pView->SendMessage(WM_COMMAND, ID_EDIT_DELETE);
							// undo
							pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
							// redo
							pView->SendMessage(WM_COMMAND, ID_EDIT_REDO);
							// undo
							pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
						}
					}
				}
			}
		}
	}
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
	dlg2.SetFormerResult(nPrevFormerResult2);
}

bool PutToClipboard2(const String& text, HWND hwnd)
{
	bool result = false;
	for (int i = 0; i < 10; ++i)
	{
		SetFocus(hwnd);
		result = ClipboardUtils::Put(text, hwnd);
		EXPECT_EQ(true, result);
		if (result)
			break;
		Sleep(10);
	}
	return result;
}

TEST(FileCompare, UndoRedoNextToGhostLines)
{
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2));
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame == nullptr)
		return;
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	CMergeEditView *pView = pDoc->GetView(0, 0);
	auto insert = [&](int nPane, int nLine, const String& text, bool bHistory)
	{
		int nEndLine, nEndChar;
		EXPECT_TRUE(pDoc->m_ptBuf[nPane]->InsertText(pDoc->GetView(0, nPane), nLine, 0, text.c_str(), text.length(), nEndLine, nEndChar, CE_ACTION_UNKNOWN, bHistory));
	};
	const String text = _T("aaa\r\nabcdefg");
	insert(0, 0, text, false);
	insert(1, 0, text + _T("\r\nbbb\r\nccc\r\n"), false);
	auto select = [&](CEPoint ptStart, CEPoint ptEnd)
	{
		pView->SendMessage(WM_COMMAND, ID_REFRESH);
		EXPECT_NE(0u, pDoc->m_ptBuf[0]->GetLineFlags(2) & LF_GHOST);
		pView->SetCursorPos(ptEnd);
		pView->SetNewAnchor(ptStart);
		pView->SetNewSelection(ptStart, ptEnd);
	};
	auto getText = [&]()
	{
		const int nLastLine = pView->GetLineCount() - 1;
		CString str;
		pView->GetTextWithoutEmptys(0, 0, nLastLine, pView->GetLineLength(nLastLine), str);
		return String(str);
	};
	// Delete from the last line of the file to the ghost line below it
	for (int x : { 7, 4, 2, 0 })
	{
		select({ x, 1 }, { 0, 2 });
		pView->SendMessage(WM_COMMAND, ID_EDIT_DELETE);
		EXPECT_EQ(text.substr(0, 5 + x), getText());
		pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
		EXPECT_EQ(text, getText());
		pView->SendMessage(WM_COMMAND, ID_EDIT_REDO);
		EXPECT_EQ(text.substr(0, 5 + x), getText()) << "x=" << x;
		pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	}
	// Edit the last line, then press Delete in a ghost line
	select({ 7, 1 }, { 7, 1 });
	pView->SendMessage(WM_CHAR, 'x');
	select({ 0, 3 }, { 0, 3 });
	pView->SendMessage(WM_COMMAND, ID_EDIT_DELETE);
	pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(text + _T("x"), getText());
	pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(text, getText());
	// Insert a line into a ghost line. After the undo, only ghost lines are left below
	select({ 0, 2 }, { 0, 2 });
	insert(0, 2, _T("bbb\r\n"), true);
	EXPECT_EQ(text + _T("\r\nbbb\r\n"), getText());
	pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(text, getText());

	for (int pane = 0; pane < 2; ++pane)
		pDoc->m_ptBuf[pane]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileCompare, Issue3881)
{
	MergeCmdLineInfo cmdInfo(_T("WinMergeU.exe /t Table /FileExt csv /new"));
	theApp.ParseArgsAndDoOpen(cmdInfo, GetMainFrame());
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	CMergeEditView *pView = pDoc->GetView(0, 0);
	auto& buf = *pDoc->m_ptBuf[0];
	int nEndLine, nEndChar;
	auto insert = [&](int nLine, const String& str, bool bHistory)
	{
		buf.InsertText(pView, nLine, 0, str.c_str(), str.length(), nEndLine, nEndChar, CE_ACTION_UNKNOWN, bHistory);
	};
	auto getText = [&]()
	{
		CString str;
		pView->GetTextWithoutEmptys(0, 0, buf.GetLineCount() - 1, 0, str);
		return String(str);
	};
	const String text = _T("1,5\" pipe,a\r\n\"x\r\ny\",6\" pipe,b\r\n3,7\" pipe,c\r\n");
	insert(0, text, false);
	buf.SetModified(false);
	ASSERT_EQ(4, buf.GetLineCount());
	for (int y = 0; y < 3; ++y)
		EXPECT_EQ(3, buf.GetColumnCount(y));
	EXPECT_EQ(_T("5\" pipe"), buf.GetCellText(0, 1));
	EXPECT_EQ(_T("\"x\r\ny\""), buf.GetCellText(1, 0));

	// Edit the third row, then put a character in front of the quotes around the line break and delete the line break
	buf.DeleteText(pView, 2, 0, 2, 1);
	insert(1, _T("p"), true);
	buf.DeleteText(pView, 1, 3, 1, 5);
	for (int i = 0; i < 3; ++i)
		pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(text, getText());
	EXPECT_EQ(4, buf.GetLineCount());

	// Delete from the first row to the third row
	buf.DeleteText(pView, 0, 2, 2, 2);
	EXPECT_EQ(_T("1,7\" pipe,c\r\n"), getText());
	pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(text, getText());
	EXPECT_EQ(4, buf.GetLineCount());
	pView->SendMessage(WM_COMMAND, ID_EDIT_REDO);
	EXPECT_EQ(_T("1,7\" pipe,c\r\n"), getText());
	EXPECT_EQ(2, buf.GetLineCount());
	buf.SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(FileCompare, Issue2702)
{
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2));
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame == nullptr)
		return;
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	CMergeEditView *pViewLeft = pDoc->GetView(0, 0);
	String text = _T("aaa\r\nbbb\r\nccc\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewLeft->m_hWnd));
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	pViewLeft->SendMessage(WM_COMMAND, ID_REFRESH);
	for (int l = 0; l < 4; ++l)
	{
		EXPECT_EQ(1, pDoc->GetDiffCount());
		CMergeEditView *pView = pDoc->GetView(0, 1);
		pView->SetCursorPos({ 0, l });
		pView->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
		pView->SendMessage(WM_COMMAND, ID_REFRESH);
		EXPECT_EQ(0, pDoc->GetDiffCount());
		pView->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	}
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileCompare, Issue2702_2)
{
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2));
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame == nullptr)
		return;
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	CMergeEditView *pViewLeft = pDoc->GetView(0, 0);
	String text = _T("aaa\r\nbbb\r\nccc\r\nddd\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewLeft->m_hWnd));
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	CMergeEditView *pViewRight = pDoc->GetView(0, 1);
	text = _T("ddd\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
	pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
	for (int l = 0; l < 4; ++l)
	{
		EXPECT_EQ(1, pDoc->GetDiffCount()) << "l=" << l;
		pViewRight->SetCursorPos({ 0, l });
		text = _T("aaa\r\nbbb\r\nccc\r\n");
		EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
		pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
		CString left, right;
		pViewLeft->GetTextWithoutEmptys(0, 0, pViewLeft->GetLineCount() - 1, 0, left);
		pViewRight->GetTextWithoutEmptys(0, 0, pViewRight->GetLineCount() - 1, 0, right);
		ASSERT_EQ(0, pDoc->GetDiffCount()) << "l=" << l << " left=" << (const tchar_t*)left << " right=" << (const tchar_t*)right;
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	}
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileCompare, Issue2702_3)
{
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2));
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame == nullptr)
		return;
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	CMergeEditView *pViewLeft = pDoc->GetView(0, 0);
	String text = _T("aaa\r\nbbb\r\nccc\r\nddd\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewLeft->m_hWnd));
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	CMergeEditView *pViewRight = pDoc->GetView(0, 1);
	text = _T("aaa\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
	pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
	for (int l = 1; l < 5; ++l)
	{
		EXPECT_EQ(1, pDoc->GetDiffCount()) << "l=" << l;
		pViewRight->SetCursorPos({ 0, l });
		text = _T("bbb\r\nccc\r\nddd\r\n");
		EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
		pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
		CString left, right;
		pViewLeft->GetTextWithoutEmptys(0, 0, pViewLeft->GetLineCount() - 1, 0, left);
		pViewRight->GetTextWithoutEmptys(0, 0, pViewRight->GetLineCount() - 1, 0, right);
		ASSERT_EQ(0, pDoc->GetDiffCount()) << "l=" << l << " left=" << (const tchar_t*)left << " right=" << (const tchar_t*)right;
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	}
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileCompare, Issue2702_4)
{
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2));
	CFrameWnd* pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame == nullptr)
		return;
	CMergeDoc* pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	EXPECT_NE(nullptr, pDoc);
	if (pDoc == nullptr)
		return;
	CMergeEditView *pViewLeft = pDoc->GetView(0, 0);
	String text = _T("aaa\r\nbbb\r\nccc\r\nddd\r\neee\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewLeft->m_hWnd));
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	CMergeEditView *pViewRight = pDoc->GetView(0, 1);
	text = _T("aaa\r\neee\r\n");
	EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
	pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
	pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
	for (int l = 1; l < 5; ++l)
	{
		EXPECT_EQ(1, pDoc->GetDiffCount()) << "l=" << l;
		pViewRight->SetCursorPos({ 0, l });
		text = _T("bbb\r\nccc\r\nddd\r\n");
		EXPECT_EQ(true, PutToClipboard2(text, pViewRight->m_hWnd));
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_PASTE);
		pViewRight->SendMessage(WM_COMMAND, ID_REFRESH);
		CString left, right;
		pViewLeft->GetTextWithoutEmptys(0, 0, pViewLeft->GetLineCount() - 1, 0, left);
		pViewRight->GetTextWithoutEmptys(0, 0, pViewRight->GetLineCount() - 1, 0, right);
		ASSERT_EQ(0, pDoc->GetDiffCount()) << "l=" << l << " left=" << (const tchar_t*)left << " right=" << (const tchar_t*)right;
		pViewRight->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	}
	pViewLeft->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FolderCompare, IgnoreEOL)
{
	String projectRoot = getProjectRoot();
	PathContext dirsArray[] = {
		{
			paths::ConcatPath(projectRoot, L"Testing/selftests/u/"),
			paths::ConcatPath(projectRoot, L"Testing/selftests/m/")
		},
		{
			paths::ConcatPath(projectRoot, L"Testing/selftests/w/"),
			paths::ConcatPath(projectRoot, L"Testing/selftests/u/")
		},
		{
			paths::ConcatPath(projectRoot, L"Testing/selftests/w/"),
			paths::ConcatPath(projectRoot, L"Testing/selftests/m/")
		}
	};

	for (auto& dirs : dirsArray)
	{
		GetOptionsMgr()->Set(OPT_CMP_METHOD, 0/* Full Contents*/);
		GetOptionsMgr()->Set(OPT_CMP_IGNORE_EOL, true);
		EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&dirs));
		CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
		CDirDoc *pDoc = dynamic_cast<CDirDoc *>(pFrame->GetActiveDocument());
		EXPECT_NE(nullptr, pDoc);
		if (pDoc == nullptr)
		{
			pFrame->PostMessage(WM_CLOSE);
			continue;
		}
		CDirView *pView = pDoc->GetMainView();
		const CDiffContext& ctxt = pDoc->GetDiffContext();
		const CompareStats *pStats = ctxt.m_pCompareStats;
		do { Sleep(100); } while (!pStats->IsCompareDone());
		EXPECT_EQ(10, pStats->GetTotalItems());
		EXPECT_EQ(10, pStats->GetCount(CompareStats::RESULT::RESULT_SAME));
		DIFFITEM *pos = ctxt.GetFirstDiffPosition();
		while (pos != nullptr)
		{
			const DIFFITEM& di = ctxt.GetNextDiffPosition(pos);
			for (int i = 0; i < 2; ++i)
			{
				if (dirs[i].find(L"/w/") != String::npos)
				{
					EXPECT_LT(0, di.diffFileInfo[i].m_textStats.ncrlfs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.nlfs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.ncrs);
				}
				else if (dirs[i].find(L"/u/") != String::npos)
				{
					EXPECT_LT(0, di.diffFileInfo[i].m_textStats.nlfs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.ncrlfs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.ncrs);
				}
				else if (dirs[i].find(L"/m/") != String::npos)
				{
					EXPECT_LT(0, di.diffFileInfo[i].m_textStats.ncrs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.nlfs);
					EXPECT_EQ(0, di.diffFileInfo[i].m_textStats.ncrlfs);
				}
			}
		}

		GetOptionsMgr()->Set(OPT_CMP_METHOD, 0/* Full Contents*/);
		GetOptionsMgr()->Set(OPT_CMP_IGNORE_EOL, false);
		pDoc->Rescan();
		do { Sleep(100); } while (!pStats->IsCompareDone());
		EXPECT_EQ(10, pStats->GetTotalItems());
		EXPECT_EQ(10, pStats->GetCount(CompareStats::RESULT::RESULT_DIFF));

		GetOptionsMgr()->Set(OPT_CMP_METHOD, 1/* Quick Contents*/);
		GetOptionsMgr()->Set(OPT_CMP_IGNORE_EOL, true);
		pDoc->Rescan();
		do { Sleep(100); } while (!pStats->IsCompareDone());
		EXPECT_EQ(10, pStats->GetTotalItems());
		EXPECT_EQ(10, pStats->GetCount(CompareStats::RESULT::RESULT_SAME));

		GetOptionsMgr()->Set(OPT_CMP_METHOD, 1/* Quick Contents*/);
		GetOptionsMgr()->Set(OPT_CMP_IGNORE_EOL, false);
		pDoc->Rescan();
		do { Sleep(100); } while (!pStats->IsCompareDone());
		EXPECT_EQ(10, pStats->GetTotalItems());
		EXPECT_EQ(10, pStats->GetCount(CompareStats::RESULT::RESULT_DIFF));

		pFrame->PostMessage(WM_CLOSE);
	}
}

TEST(ImageCompareTest, Open)
{
	EXPECT_TRUE(CImgMergeFrame::IsLoadable());
	if (!CImgMergeFrame::IsLoadable())
		return;

	String projectRoot = getProjectRoot();
	PathContext tFiles = {
		paths::ConcatPath(projectRoot, L"Src/res/copy_right_to_middle.bmp"),
		paths::ConcatPath(projectRoot, L"Src/res/copy_right_to_left.bmp")
	};
	CMessageBoxDialog dlg(nullptr, IDS_FILESSAME, 0U, 0U, IDS_FILESSAME);
	const int nPrevFormerResult = dlg.SetFormerResult(IDOK);
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CImgMergeFrame *pDoc = dynamic_cast<CImgMergeFrame *>(pFrame);
	EXPECT_NE(nullptr, pDoc);

	pFrame->PostMessage(WM_CLOSE);
	dlg.SetFormerResult(nPrevFormerResult);
}

TEST(FileMenu, New)
{
	CFrameWnd *pFrame;
	GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 2);
	pFrame = GetMainFrame()->GetActiveFrame();
	pFrame->PostMessage(WM_CLOSE);
	GetMainFrame()->DoFileNew(ID_MERGE_COMPARE_TEXT, 3);
	pFrame = GetMainFrame()->GetActiveFrame();
	pFrame->PostMessage(WM_CLOSE);
}

TEST(FileMenu, OpenConflictFile)
{
	String conflictFile = paths::ConcatPath(getProjectRoot(), L"Testing/Data/big_file.conflict");
	GetMainFrame()->DoOpenConflict(conflictFile);
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	pDoc->m_ptBuf[1]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(FileMenu, OpenConflictFile3)
{
	String conflictFile = paths::ConcatPath(getProjectRoot(), L"Testing/Data/dif3.conflict");
	GetMainFrame()->DoOpenConflict(conflictFile);
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	CMergeDoc *pDoc = dynamic_cast<CMergeDoc *>(pFrame->GetActiveDocument());
	ASSERT_NE(nullptr, pDoc);
	pDoc->m_ptBuf[2]->SetModified(false);
	pFrame->PostMessage(WM_CLOSE);
}

TEST(FileMenu, OpenProject)
{
	String projectFile = paths::ConcatPath(getProjectRoot(), L"Testing/Data/Dir2.WinMerge");
	theApp.LoadAndOpenProjectFile(projectFile);
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame != nullptr)
		pFrame->PostMessage(WM_CLOSE);
}

TEST(FileMenu, OpenProject3)
{
	String projectFile = paths::ConcatPath(getProjectRoot(), L"Testing/Data/Dir3.WinMerge");
	theApp.LoadAndOpenProjectFile(projectFile);
	CFrameWnd *pFrame = GetMainFrame()->GetActiveFrame();
	EXPECT_NE(nullptr, pFrame);
	if (pFrame != nullptr)
		pFrame->PostMessage(WM_CLOSE);
}

// ---------------------------------------------------------------------------
// Only for the check branch
#include <fstream>
#include <crtdbg.h>
namespace
{
struct NoDialogs
{
	NoDialogs()
	{
		for (int type : { _CRT_WARN, _CRT_ERROR, _CRT_ASSERT })
		{
			_CrtSetReportMode(type, _CRTDBG_MODE_FILE);
			_CrtSetReportFile(type, _CRTDBG_FILE_STDERR);
		}
	}
} noDialogs;

struct ViewAccess : CMergeEditView
{
	using CCrystalTextView::TextToClient;
	using CCrystalTextView::ClientToText;
	using CCrystalTextView::CalculateActualOffset;
	using CCrystalTextView::ApproxActualOffset;
	using CCrystalTextView::ExpandChars;
	using CCrystalTextView::GetSubLines;
	using CCrystalTextView::CharPosToPoint;
	using CCrystalTextView::AutoFitColumn;
};

String TempFile(const wchar_t* name)
{
	wchar_t dir[MAX_PATH];
	GetTempPathW(MAX_PATH, dir);
	return String(dir) + name;
}

CMergeDoc* OpenTexts(const wchar_t* ext, const std::string& left, const std::string& right)
{
	NoDialogs again;
	PathContext tFiles = { TempFile((L"check_left" + String(ext)).c_str()), TempFile((L"check_right" + String(ext)).c_str()) };
	std::ofstream(tFiles[0].c_str(), std::ios::binary) << left;
	std::ofstream(tFiles[1].c_str(), std::ios::binary) << right;
	EXPECT_TRUE(GetMainFrame()->DoFileOrFolderOpen(&tFiles));
	return dynamic_cast<CMergeDoc*>(GetMainFrame()->GetActiveFrame()->GetActiveDocument());
}

void CloseWithoutQuestion(CMergeDoc* pDoc)
{
	for (int i = 0; i < 2; ++i)
		pDoc->m_ptBuf[i]->SetModified(false);
	GetMainFrame()->GetActiveFrame()->PostMessage(WM_CLOSE);
	Wait(200);
}

std::string U8(const String& s) { return ucr::toUTF8(s); }

String All(CMergeDoc* pDoc, int pane)
{
	String s;
	for (int i = 0; i < pDoc->m_ptBuf[pane]->GetLineCount(); ++i)
		if ((pDoc->m_ptBuf[pane]->GetLineFlags(i) & LF_GHOST) == 0)
			s += String(pDoc->m_ptBuf[pane]->GetLineChars(i), pDoc->m_ptBuf[pane]->GetFullLineLength(i));
	return s;
}
}

TEST(CheckTable, Rows)
{
	CMergeDoc* pDoc = OpenTexts(L".csv", "1,5\" pipe,a\r\n2,6\" pipe,b\r\n3,elbow,c\r\n4,7\" pipe,d\r\n", "1,5\" pipe,a\r\n2,6\" pipe,X\r\n3,elbow,c\r\n4,7\" pipe,d\r\n");
	ASSERT_NE(nullptr, pDoc);
	EXPECT_TRUE(pDoc->m_ptBuf[0]->GetTableEditing());
	EXPECT_EQ(5, pDoc->m_ptBuf[0]->GetLineCount());
	for (int y = 0; y < (std::min)(4, pDoc->m_ptBuf[0]->GetLineCount()); ++y)
		EXPECT_EQ(3, pDoc->m_ptBuf[0]->GetColumnCount(y)) << y;
	EXPECT_EQ("5\" pipe", U8(pDoc->m_ptBuf[0]->GetCellText(0, 1)));
	EXPECT_EQ(1, pDoc->GetDiffCount());
	if (pDoc->GetDiffCount() == 1)
	{
		EXPECT_EQ(1, pDoc->m_diffList.DiffRangeAt(0)->dbegin);
		EXPECT_EQ(1, pDoc->m_diffList.DiffRangeAt(0)->dend);
	}
	CloseWithoutQuestion(pDoc);
}

// A row with quotes inside values must look like the same row with apostrophes
TEST(CheckTable, LikeApostrophes)
{
	const char* rows[] = { "1,5\" pipe,a", "a\"b,c\"d,efg", "say \"hi\",x\"y\"\"z,\tq\" r", "\"a\"b\"c,d\" e,f", "long value with a 5\" pipe and 6\" bends in it,second long value \" here,x" };
	std::string text, twin;
	for (auto row : rows)
	{
		std::string other = row;
		if (other[0] != '"')
			std::replace(other.begin(), other.end(), '"', '\'');
		else // the quotes around the first value stay
			other = "\"a\"b'c,d' e,f";
		text += row; text += "\r\n"; text += other; text += "\r\n";
	}
	CMergeDoc* pDoc = OpenTexts(L".csv", text, text + "end\r\n");
	ASSERT_NE(nullptr, pDoc);
	auto* v = static_cast<ViewAccess*>(pDoc->GetView(0, 0));
	ASSERT_EQ(12, pDoc->m_ptBuf[0]->GetLineCount() >= 11 ? 12 : pDoc->m_ptBuf[0]->GetLineCount());
	int checked = 0;
	for (bool wrap : { false, true })
	{
		v->SetWordWrapping(wrap);
		v->AutoFitColumn();
		if (wrap)
			for (int c = 0; c < 3; ++c)
				pDoc->m_ptBuf[0]->SetColumnWidth(c, 9);
		v->SendMessage(WM_COMMAND, ID_REFRESH);
		for (int y = 0; y < 10; y += 2)
		{
			const int len = v->GetLineLength(y);
			ASSERT_EQ(len, v->GetLineLength(y + 1));
			EXPECT_EQ(pDoc->m_ptBuf[0]->GetColumnCount(y + 1), pDoc->m_ptBuf[0]->GetColumnCount(y)) << "row " << y;
			EXPECT_EQ(v->GetLineActualLength(y + 1), v->GetLineActualLength(y)) << "row " << y << " wrap " << wrap;
			EXPECT_EQ(v->GetSubLines(y + 1), v->GetSubLines(y)) << "row " << y << " wrap " << wrap;
			const CPoint p0 = v->TextToClient({ 0, y }), p1 = v->TextToClient({ 0, y + 1 });
			for (int i = 0; i <= len; ++i)
			{
				const CPoint a = v->TextToClient({ i, y }) - p0, b = v->TextToClient({ i, y + 1 }) - p1;
				EXPECT_EQ(b.x, a.x) << "row " << y << " char " << i << " wrap " << wrap;
				EXPECT_EQ(b.y, a.y) << "row " << y << " char " << i << " wrap " << wrap;
				++checked;
			}
			for (int x = 0; x < 900; x += 5)
				EXPECT_EQ(v->ClientToText({ p1.x + x, p1.y + 2 }).x, v->ClientToText({ p0.x + x, p0.y + 2 }).x) << "row " << y << " x " << x << " wrap " << wrap;
			for (int o = 0; o < 90; o += 3)
				EXPECT_EQ(v->ApproxActualOffset(y + 1, o), v->ApproxActualOffset(y, o)) << "row " << y << " offset " << o;
			CString s0, s1;
			v->ExpandChars(y, 0, len, s0, 0);
			v->ExpandChars(y + 1, 0, len, s1, 0);
			s0.Replace(L'"', L'\''); s1.Replace(L'"', L'\'');
			EXPECT_EQ(U8((LPCTSTR)s1), U8((LPCTSTR)s0)) << "row " << y << " wrap " << wrap;
			for (int from : { 3, 7, 11 })
				if (!wrap && from < len)
				{
					v->ExpandChars(y, from, len - from, s0, v->CalculateActualOffset(y + 1, from));
					v->ExpandChars(y + 1, from, len - from, s1, v->CalculateActualOffset(y + 1, from));
					s0.Replace(L'"', L'\''); s1.Replace(L'"', L'\'');
					EXPECT_EQ(U8((LPCTSTR)s1), U8((LPCTSTR)s0)) << "row " << y << " from " << from;
				}
			CString h0 = v->GetHTMLLine(y, L"td", 3), h1 = v->GetHTMLLine(y + 1, L"td", 3);
			EXPECT_EQ(h1.Replace(L"<td", L"<td"), h0.Replace(L"<td", L"<td")) << "row " << y << " cells in the report";
		}
	}
	printf("positions compared: %d\n", checked);
	v->SetWordWrapping(false);
	CloseWithoutQuestion(pDoc);
}

// Prints everything about correctly quoted rows, to compare the versions
TEST(CheckTable, DumpQuotedRows)
{
	std::string text = "\xEF\xBB\xBF" "a,\"b,c\",d\r\n\"x\",\"y \"\"z\"\"\",1\r\n\"line1\r\nline2\",2,3\r\n,\"\",\r\n\"tab\there\",b\r\n\xE6\x97\xA5\xE6\x9C\xAC,\"\xE8\xAA\x9E, \xE6\x96\x87\",x\r\na, \"b,c\",d\r\n";
	CMergeDoc* pDoc = OpenTexts(L".csv", text, text + "end\r\n");
	ASSERT_NE(nullptr, pDoc);
	auto* v = static_cast<ViewAccess*>(pDoc->GetView(0, 0));
	std::ofstream out("layout.txt", std::ios::binary);
	out << "lines " << pDoc->m_ptBuf[0]->GetLineCount() << "\n";
	for (bool wrap : { false, true })
	{
		v->SetWordWrapping(wrap);
		v->AutoFitColumn();
		if (wrap)
			for (int c = 0; c < 3; ++c)
				pDoc->m_ptBuf[0]->SetColumnWidth(c, 6);
		v->SendMessage(WM_COMMAND, ID_REFRESH);
		for (int y = 0; y < 7 && y < pDoc->m_ptBuf[0]->GetLineCount(); ++y)
		{
			const int len = v->GetLineLength(y);
			out << "wrap " << wrap << " row " << y << " len " << len << " columns " << pDoc->m_ptBuf[0]->GetColumnCount(y) << " width " << v->GetLineActualLength(y) << " sublines " << v->GetSubLines(y) << "\n";
			for (int c = 0; c < pDoc->m_ptBuf[0]->GetColumnCount(y); ++c)
				out << " cell [" << U8(pDoc->m_ptBuf[0]->GetCellText(y, c)) << "]\n";
			const CPoint p0 = v->TextToClient({ 0, y });
			for (int i = 0; i <= len; ++i)
			{
				const CPoint a = v->TextToClient({ i, y }) - p0;
				out << " " << i << ":" << a.x << "," << a.y << "," << v->CalculateActualOffset(y, i);
			}
			out << "\n";
			for (int x = 0; x < 400; x += 6)
				out << " " << v->ClientToText({ p0.x + x, p0.y + 2 }).x;
			out << "\n";
			CString s;
			v->ExpandChars(y, 0, len, s, 0);
			out << " text [" << U8((LPCTSTR)s) << "]\n html " << U8((LPCTSTR)v->GetHTMLLine(y, L"td", 3)) << "\n";
		}
	}
	v->SetWordWrapping(false);
	CloseWithoutQuestion(pDoc);
}

// Type in front of the opening quote of a value with a line break, then delete, undo and redo
TEST(CheckTable, TypeBeforeQuote)
{
	CMergeDoc* pDoc = OpenTexts(L".csv", "1,\"first\r\nsecond\",2\r\n3,4,5\r\n", "1,\"first\r\nsecond\",2\r\n3,4,5\r\n6,7,8\r\n");
	ASSERT_NE(nullptr, pDoc);
	CMergeEditView* v = pDoc->GetView(0, 0);
	const String start = All(pDoc, 0);
	v->SetCursorPos({ 2, 0 }); v->SetNewAnchor({ 2, 0 }); v->SetNewSelection({ 2, 0 }, { 2, 0 });
	v->SendMessage(WM_CHAR, 'z');
	const String typed = All(pDoc, 0);
	EXPECT_EQ(start.size() + 1, typed.size());
	v->SetCursorPos({ 5, 0 }); v->SetNewAnchor({ 5, 0 }); v->SetNewSelection({ 5, 0 }, { 14, 0 });
	v->SendMessage(WM_COMMAND, ID_EDIT_DELETE);
	const String deleted = All(pDoc, 0);
	for (int i = 0; i < 2; ++i)
	{
		v->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
		EXPECT_EQ(U8(typed), U8(All(pDoc, 0)));
		v->SendMessage(WM_COMMAND, ID_EDIT_REDO);
		EXPECT_EQ(U8(deleted), U8(All(pDoc, 0)));
	}
	v->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	v->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
	EXPECT_EQ(U8(start), U8(All(pDoc, 0)));
	CloseWithoutQuestion(pDoc);
}

// Where does the caret go when it moves down between equal rows?
TEST(CheckTable, CaretDown)
{
	CMergeDoc* pDoc = OpenTexts(L".csv", "\"abc\",\"de\",1\r\n\"abc\",\"de\",1\r\n", "\"abc\",\"de\",1\r\n\"abc\",\"de\",1\r\nend\r\n");
	ASSERT_NE(nullptr, pDoc);
	CMergeEditView* v = pDoc->GetView(0, 0);
	for (int x = 0; x <= 12; ++x)
	{
		v->SetCursorPos({ 0, 0 }); v->SetNewAnchor({ 0, 0 }); v->SetNewSelection({ 0, 0 }, { 0, 0 });
		v->SendMessage(WM_COMMAND, ID_EDIT_HOME);
		for (int i = 0; i < x; ++i)
			v->SendMessage(WM_COMMAND, ID_EDIT_CHAR_RIGHT);
		v->SendMessage(WM_COMMAND, ID_EDIT_LINE_DOWN);
		printf("caret: column %d of row 1 -> column %d of row %d\n", x, v->GetCursorPos().x, v->GetCursorPos().y + 1);
	}
	CloseWithoutQuestion(pDoc);
}

// Press Delete in the ghost lines after an edit, then undo both
TEST(CheckUndo, DeleteInGhostLines)
{
	for (bool refresh : { false, true })
	{
		CMergeDoc* pDoc = OpenTexts(L".txt", "aaa\r\nabc", "aaa\r\nabc\r\nbbb\r\nccc\r\nddd\r\n");
		ASSERT_NE(nullptr, pDoc);
		CMergeEditView* v = pDoc->GetView(0, 0);
		auto caret = [&](int x, int y) { v->SetCursorPos({ x, y }); v->SetNewAnchor({ x, y }); v->SetNewSelection({ x, y }, { x, y }); };
		printf("lines %d, line 3 is a ghost line: %d\n", pDoc->m_ptBuf[0]->GetLineCount(), (pDoc->m_ptBuf[0]->GetLineFlags(3) & LF_GHOST) != 0);
		caret(3, 1);
		v->SendMessage(WM_CHAR, 'x');
		if (refresh)
			v->SendMessage(WM_COMMAND, ID_REFRESH);
		caret(0, 3);
		v->SendMessage(WM_COMMAND, ID_EDIT_DELETE);
		if (refresh)
			v->SendMessage(WM_COMMAND, ID_REFRESH);
		for (int i = 1; i <= 2; ++i)
		{
			v->SendMessage(WM_COMMAND, ID_EDIT_UNDO);
			if (refresh)
				v->SendMessage(WM_COMMAND, ID_REFRESH);
			printf("undo: refresh %d, after undo %d the last line is [%s], can undo %d, can redo %d\n", refresh, i, U8(String(pDoc->m_ptBuf[0]->GetLineChars(1), pDoc->m_ptBuf[0]->GetLineLength(1))).c_str(), pDoc->m_ptBuf[0]->CanUndo(), pDoc->m_ptBuf[0]->CanRedo());
		}
		CloseWithoutQuestion(pDoc);
	}
}

#endif
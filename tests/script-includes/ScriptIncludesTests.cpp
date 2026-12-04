#include "system/ScriptIncludes.h"

#include <cstdlib>
#include <iostream>
#include <map>
#include <string>

using namespace hpl;

namespace
{
	const std::wstring kMapScript = L"C:/Amnesia/custom_stories/Story/maps/hall.hps";

	// A fake disk: full path (with / separators) to file text
	class cFiles
	{
	public:
		cFiles& Add(const std::wstring& asPath, const std::string& asText)
		{
			mmapFiles[asPath] = asText;
			return *this;
		}

		tScriptFileLookup Lookup()
		{
			return [this](const std::wstring& asPath, std::string& asText)
			{
				mvRequested.push_back(asPath);
				std::map<std::wstring, std::string>::const_iterator it = mmapFiles.find(asPath);
				if (it == mmapFiles.end()) return false;
				asText = it->second;
				return true;
			};
		}

		std::vector<std::wstring> mvRequested;

	private:
		std::map<std::wstring, std::string> mmapFiles;
	};

	std::string Narrow(const std::wstring& asText)
	{
		std::string sNarrow;
		for (size_t i = 0; i < asText.size(); ++i) sNarrow += static_cast<char>(asText[i]);
		return sNarrow;
	}

	void Fail(const char* apDescription, const std::string& asExpected, const std::string& asActual)
	{
		std::cerr << "FAIL: " << apDescription << "\n  expected: [" << asExpected << "]\n  actual:   [" << asActual << "]\n";
		exit(1);
	}

	void ExpectText(const cExpandedScript& aScript, const std::string& asExpected, const char* apDescription)
	{
		if (aScript.GetText() != asExpected) Fail(apDescription, asExpected, aScript.GetText());
	}

	void ExpectNoErrors(const cExpandedScript& aScript, const char* apDescription)
	{
		if (!aScript.GetErrors().empty()) Fail(apDescription, "no errors", aScript.GetErrors()[0].GetLogMessage());
	}

	void ExpectSourceLine(const cExpandedScript& aScript, int alLine, const std::wstring& asFile, int alSourceLine,
						  const char* apDescription)
	{
		cScriptSourceLine line = aScript.GetSourceLine(alLine);
		if (line.msFile != asFile || line.mlLine != alSourceLine)
		{
			Fail(apDescription, Narrow(asFile) + ":" + std::to_string(alSourceLine),
				 Narrow(line.msFile) + ":" + std::to_string(line.mlLine));
		}
	}
}

int main()
{
	// No includes
	{
		cFiles files;
		const std::string sText = "void OnStart()\r\n{\r\n\tAddDebugMessage(\"#include\", false);\r\n}";
		cExpandedScript script = ExpandScriptIncludes(kMapScript, sText, files.Lookup());
		ExpectText(script, sText, "a script without include lines comes back unchanged");
		ExpectNoErrors(script, "a script without include lines has no errors");
		ExpectSourceLine(script, 3, kMapScript, 3, "a line of a script without includes maps to itself");
	}

	// One include from a subfolder of the map folder, as 1.5 stories write it
	{
		const std::wstring sCommon = L"C:/Amnesia/custom_stories/Story/maps/includes/common.hps";
		cFiles files;
		files.Add(sCommon, "void C(){}\r\nvoid D(){}");
		cExpandedScript script = ExpandScriptIncludes(kMapScript,
			"void A(){}\r\n#include \"includes/common.hps\"\r\nvoid B(){}\r\n", files.Lookup());
		ExpectText(script, "void A(){}\r\nvoid C(){}\r\nvoid D(){}\r\nvoid B(){}\r\n",
			"an include line is replaced by the text of the Included Script it names");
		ExpectNoErrors(script, "an include that resolves has no errors");
		ExpectSourceLine(script, 1, kMapScript, 1, "a line before the include maps to the Map Script");
		ExpectSourceLine(script, 2, sCommon, 1, "the first included line maps to line 1 of the Included Script");
		ExpectSourceLine(script, 3, sCommon, 2, "a later included line maps to its own line of the Included Script");
		ExpectSourceLine(script, 4, kMapScript, 3, "a line after the include maps back to its Map Script line");
	}

	// A nested include resolves against the Included Script's folder, not the Map Script's
	{
		const std::wstring sCommon = L"C:/Amnesia/custom_stories/Story/maps/includes/common.hps";
		const std::wstring sSounds = L"C:/Amnesia/custom_stories/Story/maps/includes/audio/sounds.hps";
		cFiles files;
		files.Add(sCommon, "void C(){}\n#include \"audio/sounds.hps\"\nvoid D(){}\n")
			 .Add(sSounds, "void S(){}\n");
		cExpandedScript script = ExpandScriptIncludes(kMapScript, "#include \"includes/common.hps\"\nvoid A(){}\n", files.Lookup());
		ExpectText(script, "void C(){}\nvoid S(){}\nvoid D(){}\nvoid A(){}\n",
			"an Included Script's own include line is replaced by the file it names");
		ExpectNoErrors(script, "a nested include that resolves has no errors");
		ExpectSourceLine(script, 2, sSounds, 1, "a nested included line maps to its own file and line");
		ExpectSourceLine(script, 3, sCommon, 3, "a line after a nested include maps back to the including file");
		ExpectSourceLine(script, 4, kMapScript, 2, "a Map Script line after nested includes maps to its own line");
	}

	// A file included a second time, directly or through another file, is skipped
	{
		const std::wstring sCommon = L"C:/Amnesia/custom_stories/Story/maps/includes/common.hps";
		const std::wstring sDoors = L"C:/Amnesia/custom_stories/Story/maps/includes/doors.hps";
		cFiles files;
		files.Add(sCommon, "void C(){}\n").Add(sDoors, "#include \"common.hps\"\nvoid Door(){}\n");
		cExpandedScript script = ExpandScriptIncludes(kMapScript,
			"#include \"includes/common.hps\"\n#include \"includes/doors.hps\"\n#include \"includes/Common.hps\"\nvoid A(){}\n",
			files.Lookup());
		ExpectText(script, "void C(){}\n\nvoid Door(){}\n\nvoid A(){}\n",
			"a repeated include, whatever its letter case, becomes an empty line");
		ExpectNoErrors(script, "repeated includes have no errors");
		ExpectSourceLine(script, 2, sDoors, 1, "a skipped include line maps to itself");
		ExpectSourceLine(script, 4, kMapScript, 3, "a skipped Map Script include line maps to itself");
	}

	// Include cycles end, with each file included once
	{
		const std::wstring sA = L"C:/Amnesia/custom_stories/Story/maps/includes/a.hps";
		const std::wstring sB = L"C:/Amnesia/custom_stories/Story/maps/includes/b.hps";
		cFiles files;
		files.Add(sA, "void A(){}\n#include \"b.hps\"\n").Add(sB, "void B(){}\n#include \"a.hps\"\n#include \"../hall.hps\"\n");
		cExpandedScript script = ExpandScriptIncludes(kMapScript, "#include \"includes/a.hps\"\nvoid OnStart(){}\n", files.Lookup());
		ExpectText(script, "void A(){}\nvoid B(){}\n\n\nvoid OnStart(){}\n",
			"files that include each other, and the Map Script, are each included once");
		ExpectNoErrors(script, "an include cycle has no errors");
	}

	// A missing Included Script
	{
		cFiles files;
		cExpandedScript script = ExpandScriptIncludes(kMapScript, "void A(){}\n#include \"includes/gone.hps\"\nvoid B(){}\n",
			files.Lookup());
		ExpectText(script, "void A(){}\n\nvoid B(){}\n", "a missing include becomes an empty line");
		if (script.GetErrors().size() != 1) Fail("a missing include gives one error", "1", std::to_string(script.GetErrors().size()));
		const cScriptIncludeError& error = script.GetErrors()[0];
		const std::string sMessage = error.GetLogMessage();
		const std::string sExpected = "Could not find include file 'includes/gone.hps' in 'C:/Amnesia/custom_stories/Story/maps/'";
		if (sMessage != sExpected) Fail("a missing include names the file and the folder searched", sExpected, sMessage);
		if (error.mIncludeLine.msFile != kMapScript || error.mIncludeLine.mlLine != 2)
		{
			Fail("a missing include error points at its include line", Narrow(kMapScript) + ":2",
				 Narrow(error.mIncludeLine.msFile) + ":" + std::to_string(error.mIncludeLine.mlLine));
		}
	}

	// Leading whitespace and \ separators
	{
		const std::wstring sCommon = L"C:/Amnesia/custom_stories/Story/maps/includes/common.hps";
		cFiles files;
		files.Add(sCommon, "void C(){}\n");
		cExpandedScript script = ExpandScriptIncludes(L"C:\\Amnesia\\custom_stories\\Story\\maps\\hall.hps",
			"  \t#include \"includes\\common.hps\"\n", files.Lookup());
		ExpectText(script, "void C(){}\n", "an indented include with \\ separators is an include");
		ExpectNoErrors(script, "an indented include with \\ separators resolves");
	}

	// Lines that are not include lines
	{
		cFiles files;
		const std::string sText =
			"string s = \"#include \\\"x.hps\\\"\";\n"
			"// #include \"x.hps\"\n"
			"#include <x.hps>\n"
			"#includes \"x.hps\"\n";
		cExpandedScript script = ExpandScriptIncludes(kMapScript, sText, files.Lookup());
		ExpectText(script, sText, "#include later in a line, the <...> form and #includes are left as they are");
		ExpectNoErrors(script, "lines that are not include lines give no errors");
		if (!files.mvRequested.empty()) Fail("no file is looked up for lines that are not include lines", "", Narrow(files.mvRequested[0]));
	}

	// An Included Script starting with a UTF-8 byte-order mark
	{
		const std::wstring sCommon = L"C:/Amnesia/custom_stories/Story/maps/includes/common.hps";
		cFiles files;
		files.Add(sCommon, "\xEF\xBB\xBFvoid C(){}\n");
		cExpandedScript script = ExpandScriptIncludes(kMapScript, "#include \"includes/common.hps\"\n", files.Lookup());
		ExpectText(script, "void C(){}\n", "an Included Script's byte-order mark is not copied into the script");
	}

	std::cout << "Included Script cases passed\n";
	return 0;
}

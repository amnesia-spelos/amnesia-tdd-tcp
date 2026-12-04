#include "system/ScriptIncludes.h"

#include <cwctype>
#include <set>

namespace hpl {

	//////////////////////////////////////////////////////////////////////////
	// HELPERS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	namespace
	{
		const char kIncludeDirective[] = "#include";
		const size_t kIncludeDirectiveLength = sizeof(kIncludeDirective) - 1;

		bool IsSpace(char alChar)
		{
			return alChar == ' ' || alChar == '\t';
		}

		/**
		 * Gets the quoted path of an include line. Returns false if the line is not one.
		 */
		bool GetIncludePath(const std::string& asLine, std::string& asPath)
		{
			size_t lPos = 0;
			while (lPos < asLine.size() && IsSpace(asLine[lPos])) ++lPos;

			if (asLine.compare(lPos, kIncludeDirectiveLength, kIncludeDirective) != 0) return false;
			lPos += kIncludeDirectiveLength;

			while (lPos < asLine.size() && IsSpace(asLine[lPos])) ++lPos;
			if (lPos >= asLine.size() || asLine[lPos] != '"') return false;

			size_t lEnd = asLine.find('"', lPos + 1);
			if (lEnd == std::string::npos || lEnd == lPos + 1) return false;

			asPath = asLine.substr(lPos + 1, lEnd - lPos - 1);
			return true;
		}

		//-----------------------------------------------------------------------

		// Script text is 8-bit; the engine widens it byte by byte, as cString::To16Char does on Windows.
		std::wstring Widen(const std::string& asText)
		{
			std::wstring sWide;
			for (size_t i = 0; i < asText.size(); ++i) sWide += static_cast<wchar_t>(static_cast<unsigned char>(asText[i]));
			return sWide;
		}

		// The inverse of Widen, as cString::To8Char does on Windows.
		std::string Narrow(const std::wstring& asText)
		{
			std::string sNarrow;
			for (size_t i = 0; i < asText.size(); ++i) sNarrow += asText[i] > 255 ? '_' : static_cast<char>(asText[i]);
			return sNarrow;
		}

		//-----------------------------------------------------------------------

		/**
		 * The folder of a file, with its trailing separator. Empty if the path has no folder.
		 */
		std::wstring GetFolder(const std::wstring& asFile)
		{
			size_t lSeparator = asFile.find_last_of(L"/\\");
			return lSeparator == std::wstring::npos ? std::wstring() : asFile.substr(0, lSeparator + 1);
		}

		bool IsRootSegment(const std::wstring& asSegment)
		{
			return asSegment.empty() || asSegment[asSegment.size() - 1] == L':';
		}

		/**
		 * Joins a folder and a relative path, with / separators and without . or .. segments.
		 */
		std::wstring ResolvePath(const std::wstring& asFolder, const std::wstring& asPath)
		{
			std::wstring sJoined = asFolder + asPath;

			std::vector<std::wstring> vSegments;
			size_t lStart = 0;
			for (int lIdx = 0; lStart <= sJoined.size(); ++lIdx)
			{
				size_t lEnd = sJoined.find_first_of(L"/\\", lStart);
				if (lEnd == std::wstring::npos) lEnd = sJoined.size();
				std::wstring sSegment = sJoined.substr(lStart, lEnd - lStart);
				lStart = lEnd + 1;

				// Only a leading empty segment, from an absolute path, is kept
				if (sSegment == L"." || (sSegment.empty() && lIdx > 0)) continue;

				if (sSegment == L".." && !vSegments.empty() && vSegments.back() != L".." &&
					!(vSegments.size() == 1 && IsRootSegment(vSegments[0])))
				{
					vSegments.pop_back();
					continue;
				}
				vSegments.push_back(sSegment);
			}

			std::wstring sResolved;
			for (size_t i = 0; i < vSegments.size(); ++i)
			{
				if (i > 0) sResolved += L'/';
				sResolved += vSegments[i];
			}
			return sResolved;
		}

		// Windows file names match whatever their letter case
		std::wstring GetFileKey(const std::wstring& asFile)
		{
			std::wstring sKey = ResolvePath(L"", asFile);
			for (size_t i = 0; i < sKey.size(); ++i) sKey[i] = static_cast<wchar_t>(std::towlower(sKey[i]));
			return sKey;
		}

		//-----------------------------------------------------------------------

		class cIncludeExpander
		{
		public:
			cIncludeExpander(const tScriptFileLookup& aLookup, std::string& asText, std::vector<cScriptSourceLine>& avLines,
							 std::vector<cScriptIncludeError>& avErrors)
				: mLookup(aLookup), msText(asText), mvLines(avLines), mvErrors(avErrors) {}

			void Expand(const std::wstring& asFile, const std::string& asText)
			{
				m_setIncluded.insert(GetFileKey(asFile));
				AddText(asFile, asText);
			}

		private:
			void AddText(const std::wstring& asFile, const std::string& asText)
			{
				int lLine = 0;
				size_t lStart = 0;
				while (lStart < asText.size())
				{
					++lLine;
					size_t lEnd = asText.find('\n', lStart);
					lEnd = lEnd == std::string::npos ? asText.size() : lEnd + 1;

					size_t lContentEnd = lEnd;
					while (lContentEnd > lStart && (asText[lContentEnd - 1] == '\n' || asText[lContentEnd - 1] == '\r')) --lContentEnd;
					std::string sContent = asText.substr(lStart, lContentEnd - lStart);
					std::string sBreak = asText.substr(lContentEnd, lEnd - lContentEnd);
					lStart = lEnd;

					std::string sIncludePath;
					if (GetIncludePath(sContent, sIncludePath))
					{
						AddInclude(asFile, lLine, sIncludePath, sBreak);
					}
					else
					{
						AddLine(asFile, lLine, sContent + sBreak);
					}
				}
			}

			void AddInclude(const std::wstring& asFile, int alLine, const std::string& asIncludePath, const std::string& asBreak)
			{
				std::wstring sFolder = GetFolder(asFile);
				std::wstring sIncluded = ResolvePath(sFolder, Widen(asIncludePath));

				std::wstring sKey = GetFileKey(sIncluded);
				if (m_setIncluded.count(sKey))
				{
					AddLine(asFile, alLine, asBreak);
					return;
				}

				std::string sText;
				if (!mLookup(sIncluded, sText))
				{
					cScriptIncludeError error;
					error.mIncludeLine.msFile = asFile;
					error.mIncludeLine.mlLine = alLine;
					error.msIncludeFile = asIncludePath;
					error.msSearchFolder = sFolder;
					mvErrors.push_back(error);

					AddLine(asFile, alLine, asBreak);
					return;
				}

				// A byte-order mark mid-script would not compile
				if (sText.compare(0, 3, "\xEF\xBB\xBF") == 0) sText.erase(0, 3);

				m_setIncluded.insert(sKey);
				AddText(sIncluded, sText);

				// The include line's own line break ends the Included Script's last line
				if (!sText.empty() && sText[sText.size() - 1] != '\n') msText += asBreak;
			}

			void AddLine(const std::wstring& asFile, int alLine, const std::string& asLine)
			{
				msText += asLine;

				cScriptSourceLine line;
				line.msFile = asFile;
				line.mlLine = alLine;
				mvLines.push_back(line);
			}

			const tScriptFileLookup& mLookup;
			std::string& msText;
			std::vector<cScriptSourceLine>& mvLines;
			std::vector<cScriptIncludeError>& mvErrors;
			std::set<std::wstring> m_setIncluded;
		};
	}

	//////////////////////////////////////////////////////////////////////////
	// PUBLIC METHODS
	//////////////////////////////////////////////////////////////////////////

	//-----------------------------------------------------------------------

	std::string cScriptIncludeError::GetLogMessage() const
	{
		return "Could not find include file '" + msIncludeFile + "' in '" + Narrow(msSearchFolder) + "'";
	}

	//-----------------------------------------------------------------------

	cScriptSourceLine cExpandedScript::GetSourceLine(int alLine) const
	{
		if (alLine >= 1 && alLine <= static_cast<int>(mvLines.size())) return mvLines[alLine - 1];

		cScriptSourceLine line;
		line.msFile = msRootFile;
		line.mlLine = alLine;
		return line;
	}

	//-----------------------------------------------------------------------

	cExpandedScript ExpandScriptIncludes(const std::wstring& asRootFile, const std::string& asRootText,
										 const tScriptFileLookup& aLookup)
	{
		cExpandedScript script;
		script.msRootFile = asRootFile;

		cIncludeExpander expander(aLookup, script.msText, script.mvLines, script.mvErrors);
		expander.Expand(asRootFile, asRootText);

		return script;
	}

	//-----------------------------------------------------------------------

};

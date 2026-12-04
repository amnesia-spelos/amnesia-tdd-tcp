#ifndef HPL_SCRIPT_INCLUDES_H
#define HPL_SCRIPT_INCLUDES_H

#include <functional>
#include <string>
#include <vector>

namespace hpl {

	//-----------------------------------------------------------------------

	/**
	 * Reads the file at a path into asText. Returns false if there is no such file.
	 */
	typedef std::function<bool(const std::wstring& asPath, std::string& asText)> tScriptFileLookup;

	//-----------------------------------------------------------------------

	/**
	 * The file and line (counted from 1) that a line of an expanded script came from.
	 */
	struct cScriptSourceLine
	{
		std::wstring msFile;
		int mlLine;
	};

	//-----------------------------------------------------------------------

	/**
	 * An include line whose Included Script does not exist.
	 */
	struct cScriptIncludeError
	{
		cScriptSourceLine mIncludeLine;	// The include line and the file holding it
		std::string msIncludeFile;		// The path as the include line writes it
		std::wstring msSearchFolder;	// The folder the path was resolved against

		/** Amnesia 1.5's message: Could not find include file '<file>' in '<path>' */
		std::string GetLogMessage() const;
	};

	//-----------------------------------------------------------------------

	/**
	 * A script with the text of its Included Scripts in place of its include lines.
	 */
	class cExpandedScript
	{
	public:
		const std::wstring& GetRootFile() const { return msRootFile; }
		const std::string& GetText() const { return msText; }
		const std::vector<cScriptIncludeError>& GetErrors() const { return mvErrors; }

		/**
		 * The file and line that line alLine (counted from 1) of the expanded text came from.
		 * A line outside the text maps to the root script's line of the same number.
		 */
		cScriptSourceLine GetSourceLine(int alLine) const;

	private:
		friend cExpandedScript ExpandScriptIncludes(const std::wstring&, const std::string&, const tScriptFileLookup&);

		std::wstring msRootFile;
		std::string msText;
		std::vector<cScriptSourceLine> mvLines;
		std::vector<cScriptIncludeError> mvErrors;
	};

	//-----------------------------------------------------------------------

	/**
	 * Replaces each include line in a script with the text of the Included Script it names.
	 * - An include line is a line whose first non-whitespace text is #include "<path>".
	 *   Text after the closing quote is ignored. Lines inside block comments count too.
	 * - The path, with / or \ separators, is relative to the folder of the file that
	 *   holds the include line. Included Scripts may include other files.
	 * - Each file is included at most once; a later include of a file already included,
	 *   the root script among them, becomes an empty line. Paths compare ignoring case.
	 * - An include of a file the lookup cannot find becomes an empty line and an error.
	 * A script without include lines comes back unchanged.
	 */
	cExpandedScript ExpandScriptIncludes(const std::wstring& asRootFile, const std::string& asRootText,
										 const tScriptFileLookup& aLookup);

	//-----------------------------------------------------------------------

};
#endif // HPL_SCRIPT_INCLUDES_H

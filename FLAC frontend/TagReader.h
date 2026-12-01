#pragma once
using namespace System;
using namespace System::IO;
using namespace System::Text;
using namespace System::Collections::Generic;
using namespace System::Text::RegularExpressions;
using namespace System::Runtime::InteropServices;

namespace FLACfrontend {

	// =========================================================================
	//  SUPPORTING TYPES (used by TagReader public API)
	// =========================================================================

	/// <summary>
	/// Result of album grouping for ReplayGain Album calculation.
	/// Holds the groups themselves plus every counter needed to build the report.
	/// </summary>
	public ref class AlbumGroupingResult
	{
	public:
		Dictionary<String^, List<String^>^>^ Groups;   // groupKey -> list of file paths
		int TotalFiles;
		int FolderCount;
		int MbCount;          // files grouped by MUSICBRAINZ_ALBUMID
		int TagCount;         // files grouped by ALBUM/ALBUMARTIST/DATE tags
		int VaCount;          // files grouped as compilation
		int UntaggedCount;    // files with no readable tags (DIR fallback)
		int SplitCopyCount;   // MBID groups split by folder (folder copies)
		int MergedByMB;       // sibling merges by MBID (reserved for future use, currently always 0)
		int MergedByTags;     // sibling merges by tags

		AlbumGroupingResult()
		{
			Groups = gcnew Dictionary<String^, List<String^>^>();
			TotalFiles = 0;
			FolderCount = 0;
			MbCount = 0;
			TagCount = 0;
			VaCount = 0;
			UntaggedCount = 0;
			SplitCopyCount = 0;
			MergedByMB = 0;
			MergedByTags = 0;
		}
	};

	/// <summary>
	/// Audio stream parameters read from a FLAC STREAMINFO metadata block.
	/// Used to build a stable "disc fingerprint" that does not depend on tags,
	/// file names, padding or lossless re-encoding with the same sample rate
	/// and bit depth.
	/// </summary>
	public ref class FlacStreamInfo
	{
	public:
		int SampleRate;
		int BitsPerSample;
		int Channels;
		__int64 TotalSamples;

		FlacStreamInfo()
		{
			SampleRate = 0;
			BitsPerSample = 0;
			Channels = 0;
			TotalSamples = 0;
		}
	};

	/// <summary>
	/// One physical disc instance inside a folder. A folder may contain more
	/// than one disc (e.g. a mixed folder with DISCNUMBER=01 and DISCNUMBER=02).
	/// Used by sibling merging to distinguish "Disc 1 of release A" from
	/// "Disc 1 of release B" and to build per-disc fingerprints.
	/// </summary>
	public ref class DiscInstance
	{
	public:
		String^ FolderPath;
		String^ DiscNumber;
		List<String^>^ Files;

		DiscInstance()
		{
			FolderPath = L"";
			DiscNumber = L"";
			Files = gcnew List<String^>();
		}
	};

	/// <summary>
	/// Compares strings with embedded numbers treated numerically,
	/// so "track2" < "track10" (unlike lexicographic order).
	/// Leading zeros inside digit runs are ignored, so "Disc1" == "Disc01",
	/// "007" == "7", "1.01" == "1.1".
	///
	/// Implements BOTH:
	///   - System::Collections::IComparer       (non-generic) — used by
	///     Array::Sort(keys, items, comparer) in BuildDiscSignature;
	///   - System::Collections::Generic::IComparer&lt;String^&gt; — used by
	///     List&lt;String^&gt;::Sort(comparer) in BuildTagReport.
	///
	/// Safe for all Unicode characters (Cyrillic, CJK, etc.) and protected
	/// against non-ASCII digit math errors and integer overflow on long runs.
	/// </summary>
	public ref class NaturalComparer
		: public System::Collections::IComparer,
		public System::Collections::Generic::IComparer<String^>
	{
	public:
		// Non-generic IComparer — used by Array::Sort(keys, items, comparer).
		virtual int Compare(Object^ a, Object^ b)
		{
			return CompareStrings(dynamic_cast<String^>(a), dynamic_cast<String^>(b));
		}

		// Generic IComparer<String^> — used by List<String^>::Sort(comparer).
		virtual int Compare(String^ a, String^ b)
		{
			return CompareStrings(a, b);
		}

	private:
		// Shared implementation used by both interface methods.
		static int CompareStrings(String^ sa, String^ sb)
		{
			if (sa == nullptr && sb == nullptr) return 0;
			if (sa == nullptr) return -1;
			if (sb == nullptr) return 1;
			int ia = 0, ib = 0;
			int la = sa->Length, lb = sb->Length;
			while (ia < la && ib < lb)
			{
				wchar_t ca = sa[ia], cb = sb[ib];
				// Strictly check for ASCII digits '0'-'9' to avoid Unicode
				// digit math errors (e.g. Arabic or Thai digits would break
				// the '- L'0'' math).
				bool isDigitA = (ca >= L'0' && ca <= L'9');
				bool isDigitB = (cb >= L'0' && cb <= L'9');

				if (isDigitA && isDigitB)
				{
					// --- Digit run: compare as natural numbers, in place ---
					int endA = ia, endB = ib;
					while (endA < la && sa[endA] >= L'0' && sa[endA] <= L'9') endA++;
					while (endB < lb && sb[endB] >= L'0' && sb[endB] <= L'9') endB++;
					// Skip leading zeros, but keep at least one digit so that
					// an all-zero run ("000") still means "0".
					int startA = ia, startB = ib;
					while (startA < endA - 1 && sa[startA] == L'0') startA++;
					while (startB < endB - 1 && sb[startB] == L'0') startB++;
					int lenA = endA - startA;
					int lenB = endB - startB;
					// No leading zeros left: the longer run is numerically larger.
					if (lenA != lenB)
						return (lenA > lenB) ? 1 : -1;
					// Same significant length: digit-by-digit comparison IS
					// numeric comparison. No parsing, no 18-digit limit, no
					// integer overflow for arbitrarily long runs.
					for (int k = 0; k < lenA; k++)
					{
						wchar_t da = sa[startA + k];
						wchar_t db = sb[startB + k];
						if (da != db)
							return (da > db) ? 1 : -1;
					}
					// Digit runs are numerically equal ("1" vs "01"):
					// continue with the rest of both strings.
					ia = endA;
					ib = endB;
				}
				else
				{
					// --- Non-digit: case-insensitive character comparison ---
					//
					// Handles separators ('.', '/', '-', ' ', '_'), letters
					// ("DiscA" vs "DiscB"), Cyrillic, CJK, etc.
					// ToLowerInvariant is safe for all Unicode: characters
					// without case (CJK) return themselves, so the comparison
					// degrades to a plain code-point comparison for them.
					int cmp = Char::ToLowerInvariant(ca) - Char::ToLowerInvariant(cb);
					if (cmp != 0) return cmp;
					ia++; ib++;
				}
			}
			// One string is a prefix of the other: shorter comes first.
			// Leading zeros were skipped in place, so "Disc1" and "Disc01"
			// are both fully consumed here and compare as equal.
			if (ia < la) return 1;
			if (ib < lb) return -1;
			return 0;
		}
	};

	// =========================================================================
	//  TAG READER
	// =========================================================================

	/// <summary>
	/// Universal tag reader for all formats supported by the application.
	/// Reads metadata directly from the file container (no external tools).
	///
	/// Supported tag sources:
	///   .flac        - native FLAC container (VORBIS_COMMENT metadata block)
	///   .ogg / .oga  - Ogg Vorbis, Ogg FLAC, Ogg Opus, Ogg Speex
	///   .wav         - RIFF WAVE (LIST/INFO chunk, id3 chunk)
	///   .aif / .aiff - AIFF/AIFC (NAME/AUTH/ANNO/(c) chunks, ID3 chunk)
	///   .w64         - Sony Wave64 (LIST/INFO-like chunk, id3 chunk)
	///   .raw         - raw PCM, no metadata
	///
	/// WAV/AIFF/W64 native fields are mapped to Vorbis-comment key names
	/// (TITLE, ARTIST, ALBUM, DATE, TRACKNUMBER, ...) so that album grouping
	/// and ReplayGain logic work identically for every format.
	///
	/// TARGET FRAMEWORK: .NET Framework 4.0 (the last version supported by
	/// Windows XP SP3). NOT .NET 2.0/3.5: System::Threading::Tasks::Parallel
	/// and String::IsNullOrWhiteSpace require 4.0. When building with VS2012
	/// or later, the XP-compatible platform toolset (v110_xp / v120_xp / ...)
	/// must be selected, otherwise the CRT will not load on XP.
	/// All methods are static.
	///
	/// Bypasses MAX_PATH (260 char) limitations using Win32 CreateFileW
	/// and pure-string path helpers (no BCL path normalization).
	///
	/// Performance note:
	///   When the caller needs BOTH a tag report and album grouping for the
	///   same file list, it MUST use ReadTagsCache() once and then call
	///   BuildTagReportFromCache() and GroupByTagsFromCache() with the same
	///   cache. The public BuildTagReport() / GroupByTags() methods are
	///   convenience wrappers that read tags again, so calling both of them
	///   would double the I/O for the whole list.
	/// </summary>
	public ref class TagReader abstract sealed
	{
	public:

		// =====================================================================
		//  PUBLIC CONFIGURATION
		// =====================================================================

		/// <summary>
		/// Attempts to clear the FILE_ATTRIBUTE_READONLY bit from a file so that a
		/// subsequent overwrite (-f) or deletion (--delete-input-file) can succeed.
		///   - Returns true when the file is NOT read-only (nothing to do) or when
		///     the attribute was successfully cleared.
		///   - Returns false when the file does not exist, cannot be accessed, or
		///     the attribute could not be cleared (e.g. insufficient permissions).
		/// The attribute is removed BEFORE the operation and is NOT restored.
		/// Never throws.
		/// </summary>
		static bool TryClearReadOnlyAttribute(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return false;
			String^ prepared = PreparePathForIo(path);
			System::UInt32 attrs = NativeGetFileAttributes(prepared);
			if (attrs == 0xFFFFFFFFu) return false;       // INVALID_FILE_ATTRIBUTES
			if ((attrs & 0x00000001u) == 0u) return true; // not read-only, nothing to do
			// Clear only the read-only bit, keep every other attribute intact.
			return NativeSetFileAttributes(prepared, attrs & ~0x00000001u);
		}

		/// <summary>
		/// When true, batch tag reading distributes file reads across the thread
		/// pool (TPL Parallel::For). When false, files are read sequentially.
		/// Driven by the "Parallel tag reading" preference checkbox in Form1.
		/// Defaults to false (sequential) for maximum compatibility.
		/// </summary>
		static bool UseParallelTagReading;

		// =====================================================================
		//  PUBLIC API - PATH PREPARATION
		// =====================================================================

		/// <summary>
		/// Prepares a file path for low-level I/O operations by prefixing it 
		/// with "\\?\" or "\\?\UNC\" to bypass Win32 path normalization and 
		/// MAX_PATH (260 characters) limitations. This preserves trailing 
		/// spaces and dots in folder/file names.
		/// </summary>
		static String^ PreparePathForIo(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return path;

			// If already prefixed, return as is (idempotent)
			if (path->StartsWith(L"\\\\?\\")) return path;

			// Handle UNC paths: \\server\share\... -> \\?\UNC\server\share\...
			if (path->StartsWith(L"\\\\"))
			{
				return L"\\\\?\\UNC\\" + path->Substring(2);
			}

			// Handle absolute local paths: C:\... -> \\?\C:\...
			if (path->Length >= 3 && path[1] == L':' && path[2] == L'\\')
			{
				return L"\\\\?\\" + path;
			}

			// For relative paths, resolve to absolute first, then prefix.
			String^ absolutePath = path;
			try { absolutePath = System::IO::Path::GetFullPath(path); }
			catch (Exception^) { return path; }   // cannot resolve - leave as is

			if (absolutePath->Length >= 3 && absolutePath[1] == L':' && absolutePath[2] == L'\\')
			{
				return L"\\\\?\\" + absolutePath;
			}

			return path;
		}

		/// <summary>
		/// Returns the directory part of a path as a PURE STRING operation.
		/// Unlike the BCL System.IO.Path.GetDirectoryName it does NOT run the
		/// path through NormalizePath/PathHelper in mscorlib, therefore:
		///   - it never throws PathTooLongException for paths >= 260 chars;
		///   - it preserves trailing spaces and dots in every path component
		///     (the BCL version silently strips them, which corrupted our
		///     group keys for torrent-style folder names).
		/// Returns "" when the path has no directory part.
		/// </summary>
		static String^ GetDirectoryNameSafe(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return L"";
			int i = path->Length - 1;
			while (i >= 0 && path[i] != L'\\' && path[i] != L'/') i--;
			if (i < 0) return L"";                    // bare file name, no directory
			String^ dir = path->Substring(0, i);
			if (dir->Length == 2 && dir[1] == L':')   // "C:\file" -> "C:\"
				return dir + L"\\";
			return dir;
		}

		/// <summary>
		/// Returns the file extension (including the leading dot) as a PURE
		/// STRING operation. Unlike the BCL System.IO.Path.GetExtension it
		/// does NOT run the path through NormalizePath/PathHelper in mscorlib,
		/// therefore it never throws PathTooLongException for paths >= 260 chars.
		/// Both '\' and '/' are treated as directory separators.
		/// Returns "" when the path has no extension.
		/// </summary>
		static String^ GetExtensionSafe(String^ filePath)
		{
			if (String::IsNullOrEmpty(filePath)) return L"";
			int lastDot = filePath->LastIndexOf('.');
			int lastBackSlash = filePath->LastIndexOf('\\');
			int lastForwardSlash = filePath->LastIndexOf('/');
			int lastSlash = lastBackSlash > lastForwardSlash ? lastBackSlash : lastForwardSlash;
			if (lastDot > lastSlash && lastDot < filePath->Length - 1)
			{
				return filePath->Substring(lastDot)->ToLowerInvariant();
			}
			return L"";
		}

		/// <summary>
		/// File existence check without ANY BCL path processing:
		/// GetFileAttributesW + "\\?\" prefix (via PreparePathForIo).
		/// Works with long paths (>= 260 chars) and preserves trailing
		/// spaces/dots. Never throws; a directory is reported as "not a file".
		/// Use it instead of File::Exists wherever user paths are checked.
		/// </summary>
		static bool FileExistsSafe(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return false;
			System::UInt32 attrs = NativeGetFileAttributes(PreparePathForIo(path));
			if (attrs == 0xFFFFFFFFu) return false;          // INVALID_FILE_ATTRIBUTES
			if ((attrs & 0x00000010u) != 0u) return false;   // FILE_ATTRIBUTE_DIRECTORY
			return true;
		}

		/// <summary>
		/// Directory existence check without ANY BCL path processing:
		/// GetFileAttributesW + "\\?\" prefix (via PreparePathForIo).
		/// Unlike Directory::Exists it returns true for directories whose PARENT
		/// components contain trailing spaces/dots or exceed MAX_PATH.
		/// Never throws.
		/// </summary>
		static bool DirectoryExistsSafe(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return false;
			System::UInt32 attrs = NativeGetFileAttributes(PreparePathForIo(path));
			if (attrs == 0xFFFFFFFFu) return false;          // INVALID_FILE_ATTRIBUTES
			return (attrs & 0x00000010u) != 0u;              // FILE_ATTRIBUTE_DIRECTORY
		}

		/// <summary>
		/// Lists all files under 'dir' using Win32 FindFirstFileW / FindNextFileW
		/// with the "\\?\"-prefixed path. Unlike
		/// Directory::GetFiles(SearchOption.AllDirectories) this:
		///   - descends into folders whose names contain trailing spaces/dots
		///     (torrent-style names created via the NT API);
		///   - supports paths longer than 260 characters;
		///   - never aborts the whole walk: unreadable folders are recorded in
		///     skippedByPermissions (access denied) or skippedByOther (any other
		///     error) and enumeration continues;
		///   - does not follow directory reparse points (junctions/symlinks),
		///     same as the BCL recursive enumeration.
		///
		/// The walk is ITERATIVE (explicit heap stack), not recursive: a
		/// pathological directory tree could overflow the 1 MB thread stack
		/// on Windows XP, and a stack overflow cannot be caught in managed code.
		/// The visit order is identical to the previous recursive version.
		///
		/// Returned paths are RAW user paths (no "\\?\" prefix), so they can be
		/// displayed and processed as usual.
		/// </summary>
		static void CollectFilesRecursive(String^ dir, List<String^>^ files, List<String^>^ skippedByPermissions, List<String^>^ skippedByOther)
		{
			if (String::IsNullOrEmpty(dir) || files == nullptr) return;
			// Work item: Key = path, Value = true  -> directory to scan,
			//                             false -> file to add.
			// A file entry is pushed as a work item too (instead of being added
			// immediately) so that the depth-first visit order stays exactly
			// the same as with recursion.
			System::Collections::Generic::Stack<KeyValuePair<String^, bool>>^ pending =
				gcnew System::Collections::Generic::Stack<KeyValuePair<String^, bool>>();
			pending->Push(KeyValuePair<String^, bool>(dir, true));
			// Reused for every directory to avoid one allocation per folder
			// on large trees (100k+ files).
			List<KeyValuePair<String^, bool>>^ entries =
				gcnew List<KeyValuePair<String^, bool>>();
			while (pending->Count > 0)
			{
				KeyValuePair<String^, bool> item = pending->Pop();
				if (!item.Value)
				{
					files->Add(item.Key);
					continue;
				}
				String^ current = item.Key;
				// "\\?\"-prefixed search root: "...\dir\*" (or "...\*" for "Z:\").
				String^ prepared = PreparePathForIo(current);
				String^ searchPattern =
					prepared->EndsWith(L"\\") ? prepared + L"*" : prepared + L"\\*";
				FindDataW fd;
				IntPtr h = NativeFindFirstFile(searchPattern, fd);
				if (h == IntPtr(-1))
				{
					int err = Marshal::GetLastWin32Error();
					if (err == 5)                       // ERROR_ACCESS_DENIED
						skippedByPermissions->Add(current);
					else if (err != 2 && err != 18)     // 2/18 = empty dir, not an error
						skippedByOther->Add(current);
					continue;
				}
				try
				{
					entries->Clear();
					do
					{
						String^ name = fd.cFileName;
						if (name == L"." || name == L"..") continue;
						bool isDirectory =
							(fd.dwFileAttributes & 0x00000010u) != 0u; // FILE_ATTRIBUTE_DIRECTORY
						if (isDirectory && (fd.dwFileAttributes & 0x00000400u) != 0u)
							continue;   // FILE_ATTRIBUTE_REPARSE_POINT: skip junctions
						String^ fullPath =
							current->EndsWith(L"\\") ? current + name : current + L"\\" + name;
						entries->Add(KeyValuePair<String^, bool>(fullPath, isDirectory));
					} while (NativeFindNextFile(h, fd));
					// Push in reverse: the first enumerated entry is popped first,
					// and a subdirectory expands on top of its parent's remaining
					// entries - exactly what the recursive call used to do.
					for (int i = entries->Count - 1; i >= 0; i--)
						pending->Push(entries[i]);
				}
				finally
				{
					NativeFindClose(h);
				}
			}
		}

		/// <summary>
		/// Converts a path that may contain 8.3 short names (e.g. "CUTEI~1.FLA")
		/// into its full long form by resolving EVERY path component through
		/// FindFirstFileW with the "\\?\" prefix. Never throws; returns the
		/// original path unchanged when it cannot be resolved.
		///
		/// Required because Windows XP Explorer puts 8.3 short paths into the
		/// drag-and-drop list (CF_HDROP) whenever the full path exceeds
		/// MAX_PATH (260 chars). The 8.3 extension is truncated to 3 chars
		/// (.flac -> .FLA), which broke the extension filter, and the short
		/// names would later corrupt output file names during encoding.
		/// Reuses the already declared NativeFindFirstFile / NativeFindClose.
		/// </summary>
		static String^ GetLongPathSafe(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return path;

			String^ work = path;

			// Strip a long-path prefix if present so we can parse the root.
			if (work->StartsWith(L"\\\\?\\UNC\\"))
				work = L"\\\\" + work->Substring(8);
			else if (work->StartsWith(L"\\\\?\\"))
				work = work->Substring(4);

			// --- Determine the root part (kept as is, never resolved) ---
			String^ root;
			int idx;

			if (work->Length >= 2 && work[0] == L'\\' && work[1] == L'\\')
			{
				// UNC root: keep \\server\share\ untouched
				int serverEnd = work->IndexOf(L'\\', 2);
				if (serverEnd < 0) return path;
				int shareEnd = work->IndexOf(L'\\', serverEnd + 1);
				if (shareEnd < 0) return path;
				root = work->Substring(0, shareEnd + 1);
				idx = shareEnd + 1;
			}
			else if (work->Length >= 3 && work[1] == L':' && work[2] == L'\\')
			{
				// Drive root: "X:\"
				root = work->Substring(0, 3);
				idx = 3;
			}
			else
			{
				// Relative or unknown format - leave untouched
				return path;
			}

			bool trailingSlash = work->EndsWith(L"\\");
			StringBuilder^ result = gcnew StringBuilder(root);

			// Walk every component after the root and resolve it. FindFirstFile
			// matches both the long name and the 8.3 alias and always returns
			// the real (long) name in cFileName.
			while (idx < work->Length)
			{
				while (idx < work->Length && work[idx] == L'\\') idx++;
				if (idx >= work->Length) break;

				int end = work->IndexOf(L'\\', idx);
				if (end < 0) end = work->Length;

				String^ comp = work->Substring(idx, end - idx);
				idx = end;

				if (comp->Length == 0) continue;

				String^ longName = comp;

				if (comp != L"." && comp != L"..")
				{
					String^ probe = result->ToString();
					if (!probe->EndsWith(L"\\")) probe += L"\\";
					probe += comp;

					FindDataW fd;
					IntPtr h = NativeFindFirstFile(PreparePathForIo(probe), fd);
					if (h != IntPtr(-1))
					{
						try { longName = fd.cFileName; }
						finally { NativeFindClose(h); }
					}
					// On probe failure keep the original component text.
				}

				if (!result->ToString()->EndsWith(L"\\")) result->Append(L"\\");
				result->Append(longName);
			}

			String^ finalPath = result->ToString();
			if (trailingSlash && !finalPath->EndsWith(L"\\")) finalPath += L"\\";
			return finalPath;
		}

		// =====================================================================
		//  PUBLIC API - TAG READING
		// =====================================================================

		/// <summary>
		/// Reads all tags from the given file and normalises them to
		/// Vorbis-comment key names (TITLE, ARTIST, ALBUM, ...).
		/// Supported: .flac, .ogg/.oga, .wav, .aif/.aiff, .w64.
		/// Returns an empty dictionary on any error (file not found, not
		/// supported, no tags, ...).
		/// Keys are case-insensitive (OrdinalIgnoreCase).
		/// If a key appears more than once, only the first occurrence is kept
		/// (matches metaflac --export-tags-to behaviour used elsewhere in the app).
		/// </summary>
		static Dictionary<String^, String^>^ ReadTags(String^ filePath)
		{
			Dictionary<String^, String^>^ empty =
				gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);

			if (String::IsNullOrEmpty(filePath))
				return empty;

			String^ ext = GetExtensionSafe(filePath);
			if (String::IsNullOrEmpty(ext))
				return empty;

			if (ext == ".flac")
				return ReadFlacTags(filePath);
			if (ext == ".ogg" || ext == ".oga")
				return ReadOggTags(filePath);
			if (ext == ".wav")
				return ReadWavTags(filePath);
			if (ext == ".aif" || ext == ".aiff")
				return ReadAiffTags(filePath);
			if (ext == ".w64")
				return ReadW64Tags(filePath);

			// .raw carries no metadata
			return empty;
		}

		/// <summary>
		/// Reads tags of every unique file in 'files' ONCE and returns a
		/// cache in the exact format GroupByTagsFromCache / BuildTagReportFromCache
		/// expect:
		///   key   = file path (OrdinalIgnoreCase)
		///   value = tag dictionary (never nullptr)
		///
		/// The cache is deduplicated by path, so passing the same path twice
		/// reads the file only once. Files that fail to read get an empty
		/// dictionary, so callers never see nullptr values.
		///
		/// Callers that need BOTH a tag report and album grouping for the same
		/// file list MUST call this method once and then pass the result to
		/// BuildTagReportFromCache() and GroupByTagsFromCache(). Calling the
		/// public BuildTagReport() / GroupByTags() instead would read the
		/// files twice.
		/// </summary>
		static Dictionary<String^, Dictionary<String^, String^>^>^ ReadTagsCache(List<String^>^ files)
		{
			Dictionary<String^, Dictionary<String^, String^>^>^ cache =
				gcnew Dictionary<String^, Dictionary<String^, String^>^>(StringComparer::OrdinalIgnoreCase);

			if (files == nullptr)
				return cache;

			// Deduplicate file paths. The cache is pre-populated with nullptr
			// so that the second pass can fill each slot exactly once.
			List<String^>^ uniqueFiles = gcnew List<String^>();
			for each (String ^ filePath in files) {
				if (!cache->ContainsKey(filePath)) {
					cache[filePath] = nullptr;
					uniqueFiles->Add(filePath);
				}
			}

			array<Dictionary<String^, String^>^>^ batchTags = ReadTagsBatch(uniqueFiles);
			for (int i = 0; i < uniqueFiles->Count; i++) {
				Dictionary<String^, String^>^ t = batchTags[i];
				if (t == nullptr) {
					t = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				}
				cache[uniqueFiles[i]] = t;
			}

			return cache;
		}

		/// <summary>
		/// Reads the FLAC STREAMINFO metadata block (block type 0) from a
		/// native .flac file. Returns nullptr for anything that is not a
		/// native FLAC stream at offset 0 (including Ogg FLAC, where the
		/// "fLaC" signature lives inside the first Ogg packet) or on any
		/// error.
		/// </summary>
		static FlacStreamInfo^ ReadStreamInfo(String^ filePath)
		{
			if (String::IsNullOrEmpty(filePath))
				return nullptr;

			FileStream^ fs = nullptr;
			try
			{
				// Bypass BCL path normalization by using SafeFileHandle from CreateFileW
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return nullptr;

				array<Byte>^ magic = gcnew array<Byte>(4);
				if (ReadExact(fs, magic, 4) != 4)
					return nullptr;
				if (magic[0] != 'f' || magic[1] != 'L' || magic[2] != 'a' || magic[3] != 'C')
					return nullptr;

				// STREAMINFO is always the first metadata block.
				array<Byte>^ header = gcnew array<Byte>(4);
				if (ReadExact(fs, header, 4) != 4)
					return nullptr;

				int blockType = header[0] & 0x7F;
				int blockLength = (header[1] << 16) | (header[2] << 8) | header[3];
				if (blockType != 0 || blockLength < 34)
					return nullptr;

				array<Byte>^ block = gcnew array<Byte>(blockLength);
				if (ReadExact(fs, block, blockLength) != blockLength)
					return nullptr;

				// STREAMINFO layout (34 bytes):
				//   16 bits  min block size
				//   16 bits  max block size
				//   24 bits  min frame size
				//   24 bits  max frame size
				//   20 bits  sample rate
				//    3 bits  (channels - 1)
				//    5 bits  (bits per sample - 1)
				//   36 bits  total samples
				//  128 bits  MD5
				// We only need sample rate, channels, bits per sample and total samples.
				int pos = 10; // skip min/max block size (4) + min/max frame size (6)

				unsigned int b0 = block[pos + 0];
				unsigned int b1 = block[pos + 1];
				unsigned int b2 = block[pos + 2];
				unsigned int b3 = block[pos + 3];
				unsigned int b4 = block[pos + 4];
				unsigned int b5 = block[pos + 5];
				unsigned int b6 = block[pos + 6];
				unsigned int b7 = block[pos + 7];

				int sampleRate = (int)((b0 << 12) | (b1 << 4) | (b2 >> 4));
				int channels = (int)(((b2 >> 1) & 0x07) + 1);
				int bitsPerSample = (int)((((b2 & 0x01) << 4) | (b3 >> 4)) + 1);
				__int64 totalSamples =
					((__int64)(b3 & 0x0F) << 32) |
					((__int64)b4 << 24) |
					((__int64)b5 << 16) |
					((__int64)b6 << 8) |
					((__int64)b7);

				FlacStreamInfo^ info = gcnew FlacStreamInfo();
				info->SampleRate = sampleRate;
				info->BitsPerSample = bitsPerSample;
				info->Channels = channels;
				info->TotalSamples = totalSamples;
				return info;
			}
			catch (Exception^)
			{
				return nullptr;
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}
		}

		/// <summary>
		/// Builds the detailed tag analysis report for a list of files.
		/// Convenience wrapper: reads tags internally. If the caller already
		/// has a cache from ReadTagsCache(), use BuildTagReportFromCache()
		/// instead to avoid a second read of every file.
		/// </summary>
		static String^ BuildTagReport(List<String^>^ files)
		{
			// Guard against null input - return empty report rather than crashing.
			if (files == nullptr) {
				return "";
			}

			return BuildTagReportFromCache(files, ReadTagsCache(files));
		}

		/// <summary>
		/// Builds the detailed tag analysis report from a pre-read tag cache.
		/// The cache MUST be produced by ReadTagsCache() for the same 'files'
		/// (or at least for every file in 'files'). Files missing from the
		/// cache are reported as "(no tags)" without reading them again.
		/// Includes per-file tags, summary statistics, unique tag keys,
		/// coverage warnings, and unique values per key.
		///
		/// The FLAC / OGG / Other counters are based on file extension, not on
		/// the actual codec: ".oga" can be Ogg FLAC or Ogg Opus, and both are
		/// counted as "OGG/Vorbis files".
		/// </summary>
		static String^ BuildTagReportFromCache(List<String^>^ files, Dictionary<String^, Dictionary<String^, String^>^>^ tagCache)
		{
			// Guard against null input - return empty report rather than crashing.
			if (files == nullptr) {
				return "";
			}

			StringBuilder^ tagOutput = gcnew StringBuilder();
			int fileCount = 0;
			int flacCount = 0;
			int oggCount = 0;
			int otherCount = 0;
			int filesWithoutTags = 0;

			Dictionary<String^, Dictionary<String^, bool>^>^ uniqueTagValues =
				gcnew Dictionary<String^, Dictionary<String^, bool>^>(StringComparer::OrdinalIgnoreCase);
			Dictionary<String^, int>^ keyFileCounts =
				gcnew Dictionary<String^, int>(StringComparer::OrdinalIgnoreCase);

			// Track tag occurrences specifically in FLAC files for accurate coverage warnings.
			Dictionary<String^, int>^ keyFlacCounts =
				gcnew Dictionary<String^, int>(StringComparer::OrdinalIgnoreCase);
			if (tagCache == nullptr)
				tagCache = gcnew Dictionary<String^, Dictionary<String^, String^>^>(StringComparer::OrdinalIgnoreCase);

			// Build the report sequentially so files stay in list order.
			for (int idx = 0; idx < files->Count; idx++)
			{
				String^ filePath = files[idx];
				fileCount++;

				Dictionary<String^, String^>^ tags = nullptr;
				if (tagCache->ContainsKey(filePath))
					tags = tagCache[filePath];
				if (tags == nullptr)
					tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);

				// Use safe extension getter to avoid PathTooLongException
				String^ extension = GetExtensionSafe(filePath);

				bool isFlac = (extension == ".flac");
				if (isFlac) flacCount++;
				else if (extension == ".oga" || extension == ".ogg") oggCount++;
				else otherCount++;

				tagOutput->AppendLine("===============================================================================");
				tagOutput->AppendFormat("FILE {0}: {1}\r\n", fileCount, filePath);
				tagOutput->AppendLine("===============================================================================");

				if (tags->Count > 0)
				{
					List<String^>^ keys = gcnew List<String^>(tags->Keys);
					keys->Sort(StringComparer::OrdinalIgnoreCase);

					for each (String ^ key in keys)
					{
						String^ value = tags[key];
						tagOutput->AppendFormat("{0}={1}\r\n", key, value);

						if (!uniqueTagValues->ContainsKey(key))
							uniqueTagValues->Add(key, gcnew Dictionary<String^, bool>());

						if (!String::IsNullOrEmpty(value))
						{
							if (!uniqueTagValues[key]->ContainsKey(value))
								uniqueTagValues[key]->Add(value, true);
						}

						if (!keyFileCounts->ContainsKey(key))
							keyFileCounts->Add(key, 0);
						keyFileCounts[key] = keyFileCounts[key] + 1;

						// Increment FLAC-specific counter only for .flac files
						if (!keyFlacCounts->ContainsKey(key))
							keyFlacCounts->Add(key, 0);
						if (isFlac) keyFlacCounts[key] = keyFlacCounts[key] + 1;
					}
				}
				else
				{
					filesWithoutTags++;
					tagOutput->AppendLine("(no tags or unsupported format)");
				}
				tagOutput->AppendLine();
			}

			// === SUMMARY ===
			tagOutput->AppendLine();
			tagOutput->AppendLine("===============================================================================");
			tagOutput->AppendLine("SUMMARY");
			tagOutput->AppendLine("===============================================================================");
			tagOutput->AppendFormat("Total files processed: {0}\r\n", fileCount);
			tagOutput->AppendFormat("FLAC files: {0}\r\n", flacCount);
			tagOutput->AppendFormat("OGG/Vorbis files: {0}\r\n", oggCount);
			tagOutput->AppendFormat("Other files (WAV, AIFF, etc.): {0}\r\n", otherCount);
			tagOutput->AppendFormat("Files with no tags: {0}\r\n", filesWithoutTags);

			// === UNIQUE TAG KEYS FOUND ===
			tagOutput->AppendLine();
			tagOutput->AppendLine("===============================================================================");
			tagOutput->AppendLine("UNIQUE TAG KEYS FOUND");
			tagOutput->AppendLine("===============================================================================");

			List<String^>^ sortedKeys = gcnew List<String^>(uniqueTagValues->Keys);
			sortedKeys->Sort(StringComparer::OrdinalIgnoreCase);
			tagOutput->AppendFormat("Total unique tag keys: {0}\r\n", sortedKeys->Count);
			tagOutput->AppendLine();

			for each (String ^ key in sortedKeys)
			{
				int valueCount = uniqueTagValues[key]->Count;
				int fileHits = keyFileCounts->ContainsKey(key) ? keyFileCounts[key] : 0;
				tagOutput->AppendFormat(
					"  {0}  ({1} unique value{2}, in {3} file{4})\r\n",
					key,
					valueCount, valueCount == 1 ? "" : "s",
					fileHits, fileHits == 1 ? "" : "s");
			}

			// === COVERAGE WARNINGS ===
			tagOutput->AppendLine();
			tagOutput->AppendLine("===============================================================================");
			tagOutput->AppendLine("COVERAGE WARNINGS");
			tagOutput->AppendLine("===============================================================================");

			bool anyWarning = false;
			array<String^>^ importantKeys = gcnew array<String^>(6) {
				L"ALBUM", L"ALBUMARTIST", L"ARTIST", L"DATE", L"DISCTOTAL", L"MUSICBRAINZ_ALBUMID"
			};

			for each (String ^ key in importantKeys)
			{
				// Use keyFlacCounts to accurately report coverage for FLAC files only
				int hits = keyFlacCounts->ContainsKey(key) ? keyFlacCounts[key] : 0;
				int flacOnly = flacCount;

				if (flacOnly > 0 && hits < flacOnly)
				{
					tagOutput->AppendFormat(
						"  {0}: present in {1}/{2} FLAC file{3} (missing in {4})\r\n",
						key, hits, flacOnly, flacOnly == 1 ? "" : "s",
						flacOnly - hits);
					anyWarning = true;
				}
			}

			if (!anyWarning)
				tagOutput->AppendLine("  All FLAC files carry the expected core tags.");

			// === UNIQUE TAG VALUES PER KEY ===
			tagOutput->AppendLine();
			tagOutput->AppendLine("===============================================================================");
			tagOutput->AppendLine("UNIQUE TAG VALUES PER KEY");
			tagOutput->AppendLine("===============================================================================");

			for each (String ^ key in sortedKeys)
			{
				Dictionary<String^, bool>^ valuesDict = uniqueTagValues[key];
				List<String^>^ sortedValues = gcnew List<String^>(valuesDict->Keys);
				sortedValues->Sort(gcnew NaturalComparer());

				tagOutput->AppendLine();
				tagOutput->AppendFormat("--- {0} ({1} unique value{2}) ---\r\n",
					key, sortedValues->Count, sortedValues->Count == 1 ? "" : "s");

				for each (String ^ val in sortedValues)
				{
					String^ displayVal = val;
					if (displayVal->Length > 200)
					{
						displayVal = displayVal->Substring(0, 200) + "...";
					}
					tagOutput->AppendFormat("  {0}\r\n", displayVal);
				}
			}

			return tagOutput->ToString();
		}

		// =====================================================================
		//  PUBLIC API - ALBUM GROUPING
		// =====================================================================

		/// <summary>
		/// LIST MODE: everything goes into one album group.
		/// </summary>
		static AlbumGroupingResult^ GroupByList(List<String^>^ files)
		{
			// Guard against null input - return an empty result rather than crashing.
			if (files == nullptr) {
				return gcnew AlbumGroupingResult();
			}

			AlbumGroupingResult^ r = gcnew AlbumGroupingResult();
			r->TotalFiles = files->Count;
			List<String^>^ all = gcnew List<String^>();
			for each (String ^ f in files) all->Add(f);
			r->Groups[L"<All Files>"] = all;
			return r;
		}

		/// <summary>
		/// FOLDER MODE: groups files by their parent directory. No tags are read.
		/// </summary>
		static AlbumGroupingResult^ GroupByFolder(List<String^>^ files)
		{
			// Guard against null input - return an empty result rather than crashing.
			if (files == nullptr) {
				return gcnew AlbumGroupingResult();
			}

			AlbumGroupingResult^ r = gcnew AlbumGroupingResult();
			r->TotalFiles = files->Count;

			Dictionary<String^, List<String^>^>^ folderFiles =
				gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

			for each (String ^ filePath in files) {
				// Use safe directory getter to avoid PathTooLongException
				String^ dir = GetDirectoryNameSafe(filePath);
				if (String::IsNullOrEmpty(dir)) dir = L".";
				if (!folderFiles->ContainsKey(dir))
					folderFiles->Add(dir, gcnew List<String^>());
				folderFiles[dir]->Add(filePath);
			}

			r->FolderCount = folderFiles->Count;
			for each (KeyValuePair<String^, List<String^>^> kv in folderFiles) {
				r->Groups[kv.Key] = kv.Value;
			}

			return r;
		}

		/// <summary>
		/// TAG MODE: the full logic with tag reading, MBID detection, folder-copy
		/// detection and sibling merging. Returns groups + all counters.
		/// Convenience wrapper: reads tags internally. If the caller already
		/// has a cache from ReadTagsCache(), use GroupByTagsFromCache()
		/// instead to avoid a second read of every file.
		/// </summary>
		static AlbumGroupingResult^ GroupByTags(List<String^>^ files)
		{
			// Guard against null input - return an empty result rather than crashing.
			if (files == nullptr) {
				return gcnew AlbumGroupingResult();
			}

			return GroupByTagsFromCache(files, ReadTagsCache(files));
		}

		/// <summary>
		/// TAG MODE: the full logic with tag reading, MBID detection, folder-copy
		/// detection and sibling merging. Returns groups + all counters.
		///
		/// Uses a pre-read tag cache instead of reading tags again. The cache
		/// MUST be produced by ReadTagsCache() for the same 'files' (or at
		/// least for every file in 'files'). Files missing from the cache are
		/// treated as having no tags.
		///
		/// ReadStreamInfo() results are cached for the duration of this call:
		/// a FLAC file that appears in multiple sibling folders (folder copy)
		/// is opened for STREAMINFO only once, not once per copy.
		/// </summary>
		static AlbumGroupingResult^ GroupByTagsFromCache(List<String^>^ files, Dictionary<String^, Dictionary<String^, String^>^>^ tagCache)
		{
			// Guard against null input - return an empty result rather than crashing.
			if (files == nullptr) {
				return gcnew AlbumGroupingResult();
			}

			AlbumGroupingResult^ r = gcnew AlbumGroupingResult();
			r->TotalFiles = files->Count;

			if (tagCache == nullptr)
				tagCache = gcnew Dictionary<String^, Dictionary<String^, String^>^>(StringComparer::OrdinalIgnoreCase);

			// Fill missing cache slots with empty dictionaries so all later
			// ContainsKey / [] lookups succeed without null checks.
			for each (String ^ filePath in files) {
				if (!tagCache->ContainsKey(filePath)) {
					tagCache[filePath] = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				}
				else if (tagCache[filePath] == nullptr) {
					tagCache[filePath] = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				}
			}

			// Per-call cache of STREAMINFO fingerprints. A file that appears
			// in more than one sibling folder (folder copy) is opened for
			// STREAMINFO only once. The dictionary is local to this call, so
			// no synchronization is needed even if ReadTagsCache() used the
			// parallel path (that path only fills tagCache, not this one).
			Dictionary<String^, FlacStreamInfo^>^ streamInfoCache =
				gcnew Dictionary<String^, FlacStreamInfo^>(StringComparer::OrdinalIgnoreCase);

			// === STEP 1: Split files by parent directory ===
			Dictionary<String^, List<String^>^>^ folderFiles =
				gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

			for each (String ^ filePath in files) {
				// Use safe directory getter
				String^ dir = GetDirectoryNameSafe(filePath);
				if (String::IsNullOrEmpty(dir)) dir = L".";
				if (!folderFiles->ContainsKey(dir))
					folderFiles->Add(dir, gcnew List<String^>());
				folderFiles[dir]->Add(filePath);
			}
			r->FolderCount = folderFiles->Count;

			// === STEP 2: Process each folder ===
			//
			// MBID groups are keyed by (MUSICBRAINZ_ALBUMID, parent folder path),
			// so that two different parents never share one MBID group. A folder
			// whose files all share one MBID is deferred to STEP 3.1b only if
			// the disc set is complete (DISCNUMBER covers 1..DISCTOTAL, or
			// DISCTOTAL is absent, meaning "single disc"). Otherwise the folder
			// is processed as a normal tag-based folder in STEP 3.2-3.4 and may
			// later be merged with its siblings in STEP 4.
			Dictionary<String^, List<String^>^>^ mbGroups =
				gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

			// Folders actually handed off to STEP 3.1b (complete disc set
			// inside the folder). STEP 3.1b is fully responsible ONLY for these;
			// every other sibling set must stay mergeable in STEP 4, even when
			// all its files carry a MUSICBRAINZ_ALBUMID. Keying the skip on
			// "every file has an MBID" was wrong: a multi-disc release split
			// over CD1/ + CD2/ never reaches STEP 3.1b (each folder alone is an
			// incomplete disc set), so it must be merged by tags in STEP 4.
			Dictionary<String^, bool>^ deferredToMb =
				gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);
			for each (KeyValuePair<String^, List<String^>^> folder in folderFiles) {
				String^ folderPath = folder.Key;
				List<String^>^ folderFileList = folder.Value;

				// --- STEP 2.1: check if all files share the same MUSICBRAINZ_ALBUMID ---
				String^ commonMB = nullptr;
				bool allSameMB = true;
				bool hasAnyMB = false;

				for each (String ^ f in folderFileList) {
					String^ mb = L"";
					if (tagCache->ContainsKey(f)) {
						Dictionary<String^, String^>^ tags = tagCache[f];
						if (tags->ContainsKey(L"MUSICBRAINZ_ALBUMID")) {
							String^ v = tags[L"MUSICBRAINZ_ALBUMID"]->Trim();
							if (v->Length > 0) {
								mb = v->ToLowerInvariant();
								hasAnyMB = true;
							}
						}
					}
					if (commonMB == nullptr) commonMB = mb;
					else if (commonMB != mb) { allSameMB = false; break; }
				}

				if (allSameMB && hasAnyMB && !String::IsNullOrEmpty(commonMB)) {
					// The whole folder shares one MBID. Defer it to STEP 3.1b
					// only if the disc set is complete within this folder.
					if (IsDiscSetComplete(folderFileList, tagCache)) {
						String^ parent = GetDirectoryNameSafe(folderPath);
						if (String::IsNullOrEmpty(parent)) parent = L".";
						String^ mbKey = commonMB + L"|" + parent->ToLowerInvariant();
						if (!mbGroups->ContainsKey(mbKey))
							mbGroups->Add(mbKey, gcnew List<String^>());
						for each (String ^ f in folderFileList) mbGroups[mbKey]->Add(f);
						// Remember the hand-off so STEP 4 can tell a folder
						// that STEP 3.1b really owns from one that merely has MBIDs.
						deferredToMb[folderPath] = true;
						continue;
					}
					// Disc set is incomplete (e.g. only Disc 2 of 2): do NOT
					// create an MBID group. Fall through and let STEP 2.2-2.4
					// treat this folder as a normal tag-based folder. STEP 4
					// may then merge it with its siblings by tags.
				}

				// --- STEP 2.2: extract signatures (albumartist, album, year) ---
				List<array<String^>^>^ fileSigs = gcnew List<array<String^>^>();
				for each (String ^ f in folderFileList) {
					String^ aa = L"";
					String^ alb = L"";
					String^ yr = L"";

					if (tagCache->ContainsKey(f)) {
						Dictionary<String^, String^>^ tags = tagCache[f];
						aa = ExtractAlbumArtist(tags);
						ParseAlbumDate(tags, alb, yr);
					}

					array<String^>^ sig = gcnew array<String^>(3);
					sig[0] = aa;
					sig[1] = alb;
					sig[2] = yr;
					fileSigs->Add(sig);
				}

				// --- STEP 2.3: folder homogeneity by ALBUM+DATE ---
				bool allSameAlbumDate = true;
				array<String^>^ firstAlbumDate = nullptr;

				for each (array<String^> ^ sig in fileSigs) {
					if (firstAlbumDate == nullptr) {
						firstAlbumDate = gcnew array<String^>(2);
						firstAlbumDate[0] = sig[1];
						firstAlbumDate[1] = sig[2];
					}
					else if (firstAlbumDate[0] != sig[1] || firstAlbumDate[1] != sig[2]) {
						allSameAlbumDate = false;
						break;
					}
				}

				if (allSameAlbumDate && firstAlbumDate != nullptr && firstAlbumDate[0]->Length > 0) {
					String^ album = firstAlbumDate[0];
					String^ year = firstAlbumDate[1];

					Dictionary<String^, bool>^ uniqueArtists =
						gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);
					bool allHaveAlbumartist = true;
					bool anyAlbumartistIsVarious = false;

					for (int fi = 0; fi < folderFileList->Count; fi++) {
						String^ f = folderFileList[fi];
						array<String^>^ sig = fileSigs[fi];

						bool hasAlbumArtistTag = false;
						String^ albumArtistValue = L"";

						if (tagCache->ContainsKey(f)) {
							Dictionary<String^, String^>^ tags = tagCache[f];
							array<String^>^ albumArtistKeys = { L"ALBUMARTIST", L"ALBUM ARTIST", L"ARTISTS" };

							for each (String ^ ak in albumArtistKeys) {
								if (tags->ContainsKey(ak)) {
									String^ av = tags[ak]->Trim();
									if (av->Length > 0) {
										hasAlbumArtistTag = true;
										albumArtistValue = av->ToLowerInvariant();
										break;
									}
								}
							}
						}

						if (!hasAlbumArtistTag) {
							allHaveAlbumartist = false;
							String^ artistValue = sig[0];
							if (artistValue->Length > 0) uniqueArtists[artistValue] = true;
						}
						else {
							if (IsVariousArtists(albumArtistValue)) anyAlbumartistIsVarious = true;
							uniqueArtists[albumArtistValue] = true;
						}
					}

					bool isCompilation = false;
					if (anyAlbumartistIsVarious) isCompilation = true;
					else if (uniqueArtists->Count > 1 && !allHaveAlbumartist) isCompilation = true;
					else if (uniqueArtists->Count == 1 && !allHaveAlbumartist) isCompilation = false;
					else if (uniqueArtists->Count > 1 && allHaveAlbumartist) isCompilation = false;

					if (isCompilation) {
						String^ groupKey = L"VA: " + album + L" | " + year + L" | " + folderPath->ToLowerInvariant();
						if (!r->Groups->ContainsKey(groupKey))
							r->Groups->Add(groupKey, gcnew List<String^>());
						for each (String ^ f in folderFileList) r->Groups[groupKey]->Add(f);
						r->VaCount += folderFileList->Count;
					}
					else if (uniqueArtists->Count == 1) {
						String^ albumartist = nullptr;
						for each (String ^ key in uniqueArtists->Keys) { albumartist = key; break; }

						String^ groupKey = L"TAG: " + albumartist + L" | " + album + L" | " + year + L" | " + folderPath->ToLowerInvariant();
						if (!r->Groups->ContainsKey(groupKey))
							r->Groups->Add(groupKey, gcnew List<String^>());
						for each (String ^ f in folderFileList) r->Groups[groupKey]->Add(f);
						r->TagCount += folderFileList->Count;
					}
					else {
						for (int fi = 0; fi < folderFileList->Count; fi++) {
							String^ f = folderFileList[fi];
							array<String^>^ sig = fileSigs[fi];
							String^ albumartist = sig[0];

							String^ groupKey = L"TAG: " + albumartist + L" | " + album + L" | " + year + L" | " + folderPath->ToLowerInvariant();
							if (!r->Groups->ContainsKey(groupKey))
								r->Groups->Add(groupKey, gcnew List<String^>());
							r->Groups[groupKey]->Add(f);
							r->TagCount++;
						}
					}
				}
				else {
					// --- STEP 2.4: folder is heterogeneous by ALBUM+DATE ---
					for (int fi = 0; fi < folderFileList->Count; fi++) {
						String^ f = folderFileList[fi];
						array<String^>^ sig = fileSigs[fi];
						String^ albumartist = sig[0];
						String^ album = sig[1];
						String^ year = sig[2];
						String^ groupKey = nullptr;

						// Priority 1: MB ID
						if (tagCache->ContainsKey(f)) {
							Dictionary<String^, String^>^ tags = tagCache[f];
							if (tags->ContainsKey(L"MUSICBRAINZ_ALBUMID")) {
								String^ mbId = tags[L"MUSICBRAINZ_ALBUMID"];
								if (!String::IsNullOrEmpty(mbId) && mbId->Trim()->Length > 0) {
									// Scope the MBID key to the folder like the
									// TAG/VA keys below. A bare MBID key merges sibling
									// folder copies of the same album (duplicate
									// MUSICBRAINZ_TRACKID values) when the ALBUM tag is
									// absent, because the copy-splitting via trackIdCounts
									// exists only in STEP 3.1b, which these files never
									// reach. Cross-folder merging, when it is possible at
									// all, is provided by STEP 4.
									groupKey = L"MB: " + mbId->Trim()->ToLowerInvariant() + L" | " + folderPath->ToLowerInvariant();
									r->MbCount++;
								}
							}
						}

						// Priority 2: tag-based
						if (groupKey == nullptr && album->Length > 0) {
							bool isCompilation = false;
							if (albumartist->Length > 0 && IsVariousArtists(albumartist))
								isCompilation = true;

							if (!isCompilation && tagCache->ContainsKey(f)) {
								Dictionary<String^, String^>^ tags = tagCache[f];
								if (tags->ContainsKey(L"COMPILATION")) {
									String^ c = tags[L"COMPILATION"]->Trim();
									if (String::Equals(c, L"1", StringComparison::OrdinalIgnoreCase))
										isCompilation = true;
								}
							}

							if (isCompilation) {
								groupKey = L"VA: " + album + L" | " + year + L" | " + folderPath->ToLowerInvariant();
								r->VaCount++;
							}
							else {
								groupKey = L"TAG: " + albumartist + L" | " + album + L" | " + year + L" | " + folderPath->ToLowerInvariant();
								r->TagCount++;
							}
						}

						// Priority 3: DIR fallback
						if (groupKey == nullptr) {
							groupKey = L"DIR: " + folderPath->ToLowerInvariant();
							r->UntaggedCount++;
						}

						if (!r->Groups->ContainsKey(groupKey))
							r->Groups->Add(groupKey, gcnew List<String^>());
						r->Groups[groupKey]->Add(f);
					}
				}
			}

			// === STEP 3.1b: process MBID groups - detect folder copies ===
			//
			// By the time we get here, mbGroups contains only folders whose
			// disc set was complete within the folder (or DISCTOTAL was absent).
			// The key is "<mbid>|<parent>". We now:
			//   - if some MUSICBRAINZ_TRACKID appears more than once across all
			//     files of the group: this is a folder copy, split by folder;
			//   - otherwise: emit a single MB: <mbid> | <parent> group.
			for each (KeyValuePair<String^, List<String^>^> mbEntry in mbGroups) {
				String^ mbKey = mbEntry.Key;
				List<String^>^ mbFiles = mbEntry.Value;

				// Split the key back into MBID and parent.
				int sep = mbKey->IndexOf('|');
				String^ commonMB = (sep > 0) ? mbKey->Substring(0, sep) : mbKey;
				String^ parent = (sep > 0) ? mbKey->Substring(sep + 1) : L"";

				Dictionary<String^, int>^ trackIdCounts =
					gcnew Dictionary<String^, int>(StringComparer::OrdinalIgnoreCase);
				bool hasAnyTrackId = false;

				for each (String ^ f in mbFiles) {
					if (tagCache->ContainsKey(f)) {
						Dictionary<String^, String^>^ tags = tagCache[f];
						if (tags->ContainsKey(L"MUSICBRAINZ_TRACKID")) {
							String^ tid = tags[L"MUSICBRAINZ_TRACKID"]->Trim()->ToLowerInvariant();
							if (!String::IsNullOrEmpty(tid)) {
								hasAnyTrackId = true;
								if (!trackIdCounts->ContainsKey(tid))
									trackIdCounts->Add(tid, 0);
								trackIdCounts[tid] = trackIdCounts[tid] + 1;
							}
						}
					}
				}

				bool hasDuplicates = false;
				for each (KeyValuePair<String^, int> kv in trackIdCounts) {
					if (kv.Value > 1) { hasDuplicates = true; break; }
				}

				if (hasAnyTrackId && hasDuplicates) {
					// Case: folder copies. Split by folder.
					Dictionary<String^, List<String^>^>^ byFolder =
						gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

					for each (String ^ f in mbFiles) {
						String^ dir = GetDirectoryNameSafe(f);
						if (String::IsNullOrEmpty(dir)) dir = L".";
						if (!byFolder->ContainsKey(dir))
							byFolder->Add(dir, gcnew List<String^>());
						byFolder[dir]->Add(f);
					}

					for each (KeyValuePair<String^, List<String^>^> folderEntry in byFolder) {
						String^ groupKey = L"MB: " + commonMB + L" | " + folderEntry.Key->ToLowerInvariant();
						if (!r->Groups->ContainsKey(groupKey))
							r->Groups->Add(groupKey, gcnew List<String^>());
						for each (String ^ f in folderEntry.Value) {
							r->Groups[groupKey]->Add(f);
							r->MbCount++;
						}
					}
					r->SplitCopyCount++;
				}
				else {
					// Case: complete disc set within one parent.
					String^ groupKey = L"MB: " + commonMB + L" | " + parent;
					if (!r->Groups->ContainsKey(groupKey))
						r->Groups->Add(groupKey, gcnew List<String^>());
					for each (String ^ f in mbFiles) {
						r->Groups[groupKey]->Add(f);
						r->MbCount++;
					}
				}
			}

			// === STEP 4: sibling merging (only for folders not owned by STEP 3.1b) ===
			//
			// For each set of sibling folders (same parent), if they all share
			// the same ALBUM + YEAR + DISCTOTAL > 1, we treat them as parts of
			// one multi-disc release and merge them.
			//
			// The set is skipped when ANY folder in it was actually deferred to
			// STEP 3.1b. STEP 3.1b keys include the parent path, so it never
			// merges two sibling folders of one release; folders whose disc set
			// is INCOMPLETE were grouped by tags in STEP 2.2-2.4 and must be
			// merged here when NO sibling is a complete disc set - otherwise a
			// multi-disc album spread over sibling folders (CD1/, CD2/) gets a
			// separate Album Gain per disc.
			//
			// In a MIXED sibling set (one folder is a complete disc set and was handed off
			// to STEP 3.1b, another is incomplete and grouped by tags) the old
			// allDeferred gate still let STEP 4 merge, and with different rips
			// of the same release all discs fell into one generation group via
			// identical audio signatures. Skipping on the first deferred folder
			// keeps every folder in the group STEP 2 / STEP 3.1b gave it. The
			// trade-off: with inconsistent DISCTOTAL tagging across siblings
			// (DISCTOTAL present in one folder only) the merge no longer
			// happens - that is conservative and safer than a false merge of
			// different rips.
			//
			// If among the siblings there are *copies* of the same disc
			// (identical audio fingerprint), we must not merge them into one
			// group - instead, we split the siblings into "generations":
			// generation 0 = original discs, generation 1 = their copies, etc.
			//
			// A disc is identified by its DISCNUMBER inside a folder. A folder
			// may contain more than one disc (e.g. a mixed folder with both
			// DISCNUMBER=01 and DISCNUMBER=02). For each disc we build a
			// fingerprint: the sequence of (SampleRate, BitsPerSample,
			// TotalSamples) for all its files, sorted by TRACKNUMBER (or by
			// file name if TRACKNUMBER is missing). This fingerprint does not
			// depend on tags, file names, padding, or lossless re-encoding with
			// the same sample rate and bit depth.
			//
			// The merge key includes the parent folder path, so that results of
			// STEP 4 for different parents never collide in the Groups dictionary.

			// Build reverse index: file -> current group key.
			// This reduces the cost of moving files during sibling merging from O(N^2) to O(N).
			Dictionary<String^, String^>^ owner =
				gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			for each (KeyValuePair<String^, List<String^>^> g in r->Groups) {
				for each (String ^ f in g.Value) {
					owner[f] = g.Key;
				}
			}

			Dictionary<String^, List<String^>^>^ parentToFolders =
				gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

			for each (String ^ folderPath in folderFiles->Keys) {
				String^ parent = GetDirectoryNameSafe(folderPath);
				if (String::IsNullOrEmpty(parent)) parent = L".";
				if (!parentToFolders->ContainsKey(parent))
					parentToFolders->Add(parent, gcnew List<String^>());
				parentToFolders[parent]->Add(folderPath);
			}

			for each (KeyValuePair<String^, List<String^>^> entry in parentToFolders) {
				if (entry.Value->Count < 2) continue;

				// Parent folder path (lower-cased) is used as part of the merge
				// key so that two independent sibling sets (from different
				// parents) never collide in the Groups dictionary.
				String^ parent = entry.Key;

				// Sort sibling folders alphabetically for deterministic generations.
				List<String^>^ siblings = gcnew List<String^>(entry.Value);
				siblings->Sort(StringComparer::OrdinalIgnoreCase);

				List<String^>^ allSiblingFiles = gcnew List<String^>();
				for each (String ^ folder in siblings)
					for each (String ^ f in folderFiles[folder])
						allSiblingFiles->Add(f);

				// Skip this sibling set as soon as ANY folder in it was
				// handed off to STEP 3.1b. Testing "every file has an MBID"
				// was wrong (see STEP 2 comment), and "every folder deferred"
				// still merged mixed complete/incomplete sibling sets.
				bool anyDeferred = false;
				for each (String ^ folder in siblings) {
					bool deferred = false;
					if (deferredToMb->TryGetValue(folder, deferred) && deferred) {
						anyDeferred = true;
						break;
					}
				}
				if (anyDeferred) continue;

				String^ commonAlbum = nullptr;
				String^ commonYear = nullptr;
				bool allSameAlbum = true;
				int commonDiscTotal = 0;
				bool allSameDiscTotal = true;

				for each (String ^ f in allSiblingFiles) {
					String^ alb = L"";
					String^ yr = L"";
					int dt = 0;

					if (tagCache->ContainsKey(f)) {
						Dictionary<String^, String^>^ tags = tagCache[f];
						ParseAlbumDate(tags, alb, yr);
						if (tags->ContainsKey(L"DISCTOTAL")) Int32::TryParse(tags[L"DISCTOTAL"]->Trim(), dt);
						else if (tags->ContainsKey(L"TOTALDISCS")) Int32::TryParse(tags[L"TOTALDISCS"]->Trim(), dt);
					}

					if (commonAlbum == nullptr) { commonAlbum = alb; commonYear = yr; commonDiscTotal = dt; }
					else {
						if (commonAlbum != alb || commonYear != yr) { allSameAlbum = false; break; }
						if (commonDiscTotal != dt) { allSameDiscTotal = false; break; }
					}
				}

				if (!(allSameAlbum && allSameDiscTotal && commonDiscTotal > 1 && !String::IsNullOrEmpty(commonAlbum)))
					continue;

				// Determine whether we are dealing with a compilation.
				String^ albumartist = L"";
				bool isCompilation = false;

				if (tagCache->ContainsKey(allSiblingFiles[0])) {
					Dictionary<String^, String^>^ firstTags = tagCache[allSiblingFiles[0]];
					albumartist = ExtractAlbumArtist(firstTags);
					if (albumartist->Length > 0 && IsVariousArtists(albumartist))
						isCompilation = true;
					if (!isCompilation && firstTags->ContainsKey(L"COMPILATION")) {
						String^ c = firstTags[L"COMPILATION"]->Trim();
						if (String::Equals(c, L"1", StringComparison::OrdinalIgnoreCase)) isCompilation = true;
					}
				}

				// --- Build per-disc instances for each sibling folder ---
				//
				// A folder may contain one or more discs (grouped by DISCNUMBER).
				// For each (folder, DISCNUMBER) pair we create a DiscInstance and
				// compute its audio fingerprint. Instances with the same
				// fingerprint are copies of the same physical disc.
				Dictionary<String^, List<DiscInstance^>^>^ signatureToInstances =
					gcnew Dictionary<String^, List<DiscInstance^>^>(StringComparer::OrdinalIgnoreCase);

				for each (String ^ folder in siblings) {
					// Group files of this folder by DISCNUMBER.
					Dictionary<String^, List<String^>^>^ byDisc =
						gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

					for each (String ^ f in folderFiles[folder]) {
						String^ disc = L"";
						if (tagCache->ContainsKey(f)) {
							Dictionary<String^, String^>^ tags = tagCache[f];
							if (tags->ContainsKey(L"DISCNUMBER")) {
								// Canonicalize here to prevent "1" and "01" 
								// from being split into two separate DiscInstance objects.
								disc = CanonicalDiscKey(tags[L"DISCNUMBER"]);
							}
						}

						if (!byDisc->ContainsKey(disc))
							byDisc->Add(disc, gcnew List<String^>());

						byDisc[disc]->Add(f);
					}

					// Create one DiscInstance per DISCNUMBER and compute its fingerprint.
					for each (KeyValuePair<String^, List<String^>^> discEntry in byDisc) {
						DiscInstance^ inst = gcnew DiscInstance();
						inst->FolderPath = folder;
						inst->DiscNumber = discEntry.Key;
						inst->Files = discEntry.Value;
						String^ sig = BuildDiscSignature(inst->Files, tagCache, streamInfoCache);
						if (!signatureToInstances->ContainsKey(sig))
							signatureToInstances->Add(sig, gcnew List<DiscInstance^>());
						signatureToInstances[sig]->Add(inst);
					}
				}

				// Number of generations = maximum number of copies of any one disc.
				int generationCount = 0;
				for each (List<DiscInstance^> ^ instances in signatureToInstances->Values)
					if (instances->Count > generationCount) generationCount = instances->Count;

				// --- Emit one group per generation ---
				//
				// The order of instances inside each signature follows the order
				// in which folders were added (siblings sorted alphabetically),
				// so generation i is the i-th copy of each distinct disc.
				//
				// The merge key contains the parent folder path, so that two
				// independent sibling sets (from different parents) never
				// collide in the Groups dictionary.
				for (int gen = 0; gen < generationCount; gen++) {
					List<String^>^ generationFiles = gcnew List<String^>();

					for each (List<DiscInstance^> ^ instances in signatureToInstances->Values) {
						if (gen < instances->Count) {
							DiscInstance^ inst = instances[gen];
							for each (String ^ f in inst->Files)
								generationFiles->Add(f);
						}
					}

					String^ mergeKey;
					if (isCompilation)
						mergeKey = L"VA: " + commonAlbum + L" | " + commonYear + L" | " + parent->ToLowerInvariant();
					else
						mergeKey = L"TAG: " + albumartist + L" | " + commonAlbum + L" | " + commonYear + L" | " + parent->ToLowerInvariant();

					if (generationCount > 1)
						mergeKey += L" [" + (gen + 1).ToString() + L"]";

					if (!r->Groups->ContainsKey(mergeKey))
						r->Groups->Add(mergeKey, gcnew List<String^>());

					// O(1) file transfer using the reverse index.
					for each (String ^ f in generationFiles) {
						String^ oldKey = nullptr;
						if (owner->TryGetValue(f, oldKey)) {
							if (oldKey != mergeKey) {
								r->Groups[oldKey]->Remove(f);
								r->Groups[mergeKey]->Add(f);
								owner[f] = mergeKey;
							}
						}
						else {
							// Fallback: file wasn't in the index (should not happen, but safe)
							r->Groups[mergeKey]->Add(f);
							owner[f] = mergeKey;
						}
					}
				}
				r->MergedByTags++;
			}

			// Clean up empty groups created during moves
			List<String^>^ emptyKeys = gcnew List<String^>();
			for each (KeyValuePair<String^, List<String^>^> g in r->Groups)
				if (g.Value->Count == 0) emptyKeys->Add(g.Key);
			for each (String ^ k in emptyKeys) r->Groups->Remove(k);

			return r;
		}

		/// <summary>
		/// Builds the "ALBUM GROUPING PREVIEW" text from a grouping result.
		/// Set isPreview to true to get the "(before encode)" header used by the encode dialog.
		/// </summary>
		static String^ BuildReport(AlbumGroupingResult^ r, bool isPreview)
		{
			StringBuilder^ out = gcnew StringBuilder();
			out->AppendLine("===============================================================================");
			if (isPreview)
				out->AppendLine("ALBUM GROUPING PREVIEW (before encode)");
			else
				out->AppendLine("ALBUM GROUPING PREVIEW");
			out->AppendLine("===============================================================================");

			out->AppendFormat("Total files: {0}\r\n", r->TotalFiles);
			out->AppendFormat("Folders: {0}\r\n", r->FolderCount);
			out->AppendFormat("Album groups: {0}\r\n", r->Groups->Count);
			out->AppendLine();

			out->AppendLine("Key type statistics:");
			out->AppendFormat("  MB  (MusicBrainz ID):  {0} files\r\n", r->MbCount);
			out->AppendFormat("  TAG (album tags):      {0} files\r\n", r->TagCount);
			out->AppendFormat("  VA  (compilation):     {0} files\r\n", r->VaCount);
			out->AppendFormat("  DIR (folder fallback): {0} files\r\n", r->UntaggedCount);
			out->AppendLine();

			if (r->SplitCopyCount > 0)
			{
				out->AppendLine("NOTE:");
				out->AppendFormat("  {0} MBID group(s) contained duplicate MUSICBRAINZ_TRACKID values\r\n", r->SplitCopyCount);
				out->AppendLine("  (folder copies detected) and were split by folder.");
				out->AppendLine();
			}

			out->AppendLine("Sibling merging:");
			out->AppendFormat("  Merged by MB_ID:       {0} groups\r\n", r->MergedByMB);
			out->AppendFormat("  Merged by tags:        {0} groups\r\n", r->MergedByTags);
			out->AppendLine();

			if (r->UntaggedCount > 0)
			{
				out->AppendLine("WARNING:");
				out->AppendFormat("  {0} file(s) have no readable ALBUM or MUSICBRAINZ_ALBUMID tag\r\n", r->UntaggedCount);
				out->AppendLine("  and were grouped by folder instead.");
				out->AppendLine();
			}

			out->AppendLine("===============================================================================");
			out->AppendLine("ALBUM GROUPS");
			out->AppendLine("===============================================================================");

			int groupNum = 0;
			for each (KeyValuePair<String^, List<String^>^> g in r->Groups) {
				groupNum++;
				out->AppendLine("--------------------------------------------------------------------------------");
				out->AppendFormat("GROUP {0}: {1}\r\n", groupNum, g.Key);
				out->AppendFormat("Files: {0}\r\n", g.Value->Count);
				out->AppendLine("--------------------------------------------------------------------------------");

				for each (String ^ f in g.Value) {
					String^ keyType = L"TAG";
					if (g.Key->StartsWith(L"MB: ")) keyType = L"MB";
					else if (g.Key->StartsWith(L"VA: ")) keyType = L"VA";
					else if (g.Key->StartsWith(L"DIR: ")) keyType = L"DIR";
					out->AppendFormat("  [{0}] {1}\r\n", keyType, f);
				}
				out->AppendLine();
			}

			return out->ToString();
		}

	private:

		// =====================================================================
		//  PRIVATE - 1. NATIVE INTEROP (P/Invoke declarations)
		// =====================================================================

		/// <summary>
		/// P/Invoke declaration for CreateFileW to bypass .NET path normalization.
		/// </summary>
		[DllImport("kernel32.dll", EntryPoint = "CreateFileW", CharSet = CharSet::Unicode, SetLastError = true)]
		static IntPtr NativeCreateFileRead(
			String^ name,
			System::UInt32 desiredAccess,
			System::UInt32 shareMode,
			IntPtr securityAttributes,
			System::UInt32 creationDisposition,
			System::UInt32 flagsAndAttributes,
			IntPtr templateFile);

		/// <summary>
		/// P/Invoke declaration for GetFileAttributesW: attributes of a file or
		/// directory. Returns INVALID_FILE_ATTRIBUTES (0xFFFFFFFF) on failure.
		/// Unlike File::GetAttributes it performs no path normalization and
		/// never throws PathTooLongException.
		/// </summary>
		[DllImport("kernel32.dll", EntryPoint = "GetFileAttributesW", CharSet = CharSet::Unicode, SetLastError = true)]
		static System::UInt32 NativeGetFileAttributes(String^ name);

		/// <summary>
		/// P/Invoke declaration for SetFileAttributesW: sets the attributes of a
		/// file or directory. Returns non-zero on success. Unlike
		/// File::SetAttributes it performs no path normalization and never throws
		/// PathTooLongException.
		/// </summary>
		[DllImport("kernel32.dll", EntryPoint = "SetFileAttributesW", CharSet = CharSet::Unicode, SetLastError = true)]
		static bool NativeSetFileAttributes(String^ name, System::UInt32 fileAttributes);

		/// <summary>
		/// Managed mirror of WIN32_FIND_DATAW (592 bytes, Unicode).
		/// FILETIME fields are kept as raw low/high DWORD pairs so the layout
		/// matches the native structure exactly.
		/// </summary>
		[StructLayout(LayoutKind::Sequential, CharSet = CharSet::Unicode)]
		value struct FindDataW
		{
		public:
			System::UInt32 dwFileAttributes;
			System::UInt32 ftCreationTimeLow;
			System::UInt32 ftCreationTimeHigh;
			System::UInt32 ftLastAccessTimeLow;
			System::UInt32 ftLastAccessTimeHigh;
			System::UInt32 ftLastWriteTimeLow;
			System::UInt32 ftLastWriteTimeHigh;
			System::UInt32 nFileSizeHigh;
			System::UInt32 nFileSizeLow;
			System::UInt32 dwReserved0;
			System::UInt32 dwReserved1;
			[MarshalAs(UnmanagedType::ByValTStr, SizeConst = 260)]
				String^ cFileName;
			[MarshalAs(UnmanagedType::ByValTStr, SizeConst = 14)]
				String^ cAlternateFileName;
		};

		[DllImport("kernel32.dll", EntryPoint = "FindFirstFileW",
			CharSet = CharSet::Unicode, SetLastError = true)]
			static IntPtr NativeFindFirstFile(String^ fileName, FindDataW% findFileData);

		[DllImport("kernel32.dll", EntryPoint = "FindNextFileW",
			CharSet = CharSet::Unicode, SetLastError = true)]
			static bool NativeFindNextFile(IntPtr findHandle, FindDataW% findFileData);

		[DllImport("kernel32.dll", EntryPoint = "FindClose")]
			static bool NativeFindClose(IntPtr findHandle);

		// =====================================================================
		//  PRIVATE - 2. LOW-LEVEL FILE I/O
		// =====================================================================

		/// <summary>
		/// Opens a file for reading bypassing ALL BCL and Win32 path 
		/// normalization. The "\\?\"-prefixed path is passed straight to 
		/// the file system, preserving trailing spaces/dots and supporting
		/// long paths (>= 260 chars).
		/// Returns nullptr if the file cannot be opened.
		/// </summary>
		static FileStream^ OpenReadSafe(String^ path)
		{
			if (String::IsNullOrEmpty(path)) return nullptr;

			String^ preparedPath = PreparePathForIo(path);

			// GENERIC_READ (0x80000000), FILE_SHARE_READ (0x00000001), 
			// OPEN_EXISTING (3), FILE_ATTRIBUTE_NORMAL (0x00000080)
			IntPtr h = NativeCreateFileRead(
				preparedPath,
				0x80000000u,
				0x00000001u,
				IntPtr::Zero,
				3u,
				0x00000080u,
				IntPtr::Zero);

			// INVALID_HANDLE_VALUE is (IntPtr)(-1)
			if (h == IntPtr(-1))
			{
				return nullptr;
			}

			// Wrap the native handle. 'true' means FileStream owns the handle 
			// and will close it when disposed. This constructor exists in .NET 2.0+
			// and does NOT perform any path normalization.
			Microsoft::Win32::SafeHandles::SafeFileHandle^ safeHandle =
				gcnew Microsoft::Win32::SafeHandles::SafeFileHandle(h, true);

			return gcnew FileStream(safeHandle, FileAccess::Read);
		}

		/// <summary>
		/// Reads exactly 'count' bytes from a stream into 'buffer'.
		/// Returns the number of bytes actually read (may be less than
		/// 'count' only if the stream reaches EOF).
		/// </summary>
		static int ReadExact(Stream^ s, array<Byte>^ buffer, int count)
		{
			int total = 0;
			while (total < count)
			{
				int n = s->Read(buffer, total, count - total);
				if (n <= 0) break;
				total += n;
			}
			return total;
		}

		/// <summary>
		/// Skips 'count' bytes in a stream. Uses Seek() when the stream is
		/// seekable (fast, no allocation) and falls back to a 64 KB scratch
		/// buffer otherwise. Never throws.
		/// </summary>
		static void SkipBytes(Stream^ s, int count)
		{
			if (count <= 0) return;

			// Fast path: seek directly. Avoids 10 000 x 4 KB reads when skipping
			// the 'data' chunk of a 40 MB WAV on a slow / network drive, and
			// avoids silently bailing out when a network read returns 0 early.
			if (s->CanSeek)
			{
				s->Seek(count, SeekOrigin::Current);
				return;
			}

			// Slow path for non-seekable streams (e.g. pipes).
			array<Byte>^ scratch = gcnew array<Byte>(65536);
			while (count > 0)
			{
				int toRead = count < scratch->Length ? count : scratch->Length;
				int n = s->Read(scratch, 0, toRead);
				if (n <= 0) break;
				count -= n;
			}
		}

		/// <summary>
		/// Reads a little-endian 32-bit unsigned integer from a byte array.
		/// </summary>
		static int ReadUInt32LE(array<Byte>^ buf, int offset)
		{
			return (int)(buf[offset]
				| (buf[offset + 1] << 8)
				| (buf[offset + 2] << 16)
				| (buf[offset + 3] << 24));
		}

		/// <summary>
		/// Reads a big-endian 32-bit unsigned integer from a byte array.
		/// </summary>
		static unsigned int ReadUInt32BE(array<Byte>^ buf, int offset)
		{
			return ((unsigned int)buf[offset] << 24)
				| ((unsigned int)buf[offset + 1] << 16)
				| ((unsigned int)buf[offset + 2] << 8)
				| ((unsigned int)buf[offset + 3]);
		}

		/// <summary>
		/// Reads a little-endian 64-bit unsigned integer from a byte array.
		/// </summary>
		static unsigned __int64 ReadUInt64LE(array<Byte>^ buf, int offset)
		{
			unsigned __int64 v = 0;
			for (int i = 7; i >= 0; i--)
				v = (v << 8) | (unsigned __int64)buf[offset + i];
			return v;
		}

		/// <summary>
		/// Reads a chunk of 'count' bytes from a stream into a managed array.
		/// Returns nullptr on EOF / short read.
		/// </summary>
		static array<Byte>^ ReadBlock(Stream^ s, int count)
		{
			if (count <= 0) return gcnew array<Byte>(0);
			array<Byte>^ buf = gcnew array<Byte>(count);
			if (ReadExact(s, buf, count) != count) return nullptr;
			return buf;
		}

		// =====================================================================
		//  PRIVATE - 3. STRING DECODING HELPERS
		// =====================================================================


		// Shared UTF-8 encoders. A UTF8Encoding instance is immutable and
		// GetString is thread-safe, so one instance per configuration serves both
		// the sequential and the parallel tag reading paths.
		static initonly UTF8Encoding^ StrictUtf8;    // (false, true): throws on invalid bytes
		static initonly UTF8Encoding^ LosslessUtf8;  // (false, false): U+FFFD replacement, never throws

		// Type initializer: runs once, before the first use of any TagReader member.
		static TagReader()
		{
			StrictUtf8 = gcnew UTF8Encoding(false, true);
			LosslessUtf8 = gcnew UTF8Encoding(false, false);
		}

		/// <summary>
		/// Decodes a byte range as UTF-8, falling back to a legacy single-byte
		/// code page when the bytes are not valid UTF-8 or contain U+FFFD
		/// padding.
		///
		/// Fallback order:
		///   1. Strict UTF-8 (0..3 trailing bytes trimmed).
		///   2. System ANSI code page, accepted only when the result looks
		///      plausible. RIFF INFO is historically written in the code page
		///      of the machine that created the file, so on a Russian Windows XP
		///      box (ACP 1251) Cyrillic tags are CP1251 and decoding them as
		///      CP1252 yields mojibake ("Привет" -> "Ïðèâåò").
		///   3. Windows-1252 - the documented default for Western RIFF INFO.
		///
		/// Plausibility checks for step 2 (heuristic, not a language detector):
		///   - strict decoding: a byte undefined in the code page (e.g. 0x98 in
		///     CP1251) throws and disqualifies the candidate;
		///   - no C1 control characters in the result;
		///   - for single-byte code pages only: no Latin letter glued to a
		///     Cyrillic/Greek/Hebrew/Arabic/Thai letter inside one word
		///     ("Motцrhead" instead of "Motörhead"). Latin-with-diacritics code
		///     pages (1250/1254/1257) legitimately mix with ASCII and are not
		///     penalised; DBCS code pages (932/936/949/950) are excluded too.
		///
		/// Known limitation: text made ENTIRELY of high-byte Latin-1 letters
		/// (e.g. "ÆØÅ") is indistinguishable from Cyrillic by byte statistics
		/// alone and will be decoded with the ACP. Never throws.
		/// </summary>
		static String^ DecodeAnsiOrUtf8(array<Byte>^ data, int offset, int length)
		{
			if (length <= 0) return L"";

			// 1. Try strict UTF-8, trimming 0..3 trailing bytes.
			//    Writers sometimes append padding bytes (0xEF 0xBF 0xBD = U+FFFD
			//    in UTF-8) after the actual string. If the result contains U+FFFD,
			//    treat it as a failure and try a shorter prefix.
			for (int trim = 0; trim < 4 && length - trim > 0; trim++)
			{
				try
				{
					UTF8Encoding^ strictUtf8 = StrictUtf8;
					String^ s = strictUtf8->GetString(data, offset, length - trim);
					if (s->IndexOf((wchar_t)0xFFFD) < 0)
						return s;
					// Contains U+FFFD: the encoder wrote garbage. Try trimming.
				}
				catch (Exception^) { /* try trimming one more byte */ }
			}
			// 2. System ANSI code page, with plausibility checks.
			try
			{
				// On .NET Framework Encoding::Default is the system ANSI code
				// page (GetACP), NOT UTF-8 as it is on .NET Core.
				int acp = Encoding::Default->CodePage;
				if (acp != 1252 && acp != 65001)
				{
					// Strict decoding throws on bytes undefined in this code page.
					Encoding^ acpEnc = Encoding::GetEncoding(
						acp,
						EncoderFallback::ExceptionFallback,
						DecoderFallback::ExceptionFallback);
					String^ acpText = acpEnc->GetString(data, offset, length);
					bool plausible = true;
					for (int i = 0; i < acpText->Length; i++)
					{
						wchar_t c = acpText[i];
						// C1 controls never appear in real tag text.
						if (c >= 0x0080 && c <= 0x009F) { plausible = false; break; }
					}
					if (plausible && acpEnc->IsSingleByte)
					{
						for (int i = 0; i + 1 < acpText->Length; i++)
						{
							wchar_t a = acpText[i];
							wchar_t b = acpText[i + 1];
							bool aLatin = (a >= L'A' && a <= L'Z') || (a >= L'a' && a <= L'z');
							bool bLatin = (b >= L'A' && b <= L'Z') || (b >= L'a' && b <= L'z');
							// Non-Latin scripts: Greek, Cyrillic, Armenian, Hebrew,
							// Arabic (0x0370-0x06FF) and Thai (0x0E00-0x0E7F).
							bool aOther = ((a >= 0x0370 && a <= 0x06FF) || (a >= 0x0E00 && a <= 0x0E7F))
								&& Char::IsLetter(a);
							bool bOther = ((b >= 0x0370 && b <= 0x06FF) || (b >= 0x0E00 && b <= 0x0E7F))
								&& Char::IsLetter(b);
							if ((aLatin && bOther) || (aOther && bLatin))
							{
								plausible = false;
								break;
							}
						}
					}
					if (plausible)
						return acpText;
				}
			}
			catch (Exception^) { /* ACP unavailable, or bytes undefined in it */ }
			// 3. Not valid UTF-8 and the ACP result is implausible (or ACP is
			//    1252 itself). Fall back to Windows-1252, the historical RIFF
			//    INFO encoding.
			try
			{
				return gcnew String(Encoding::GetEncoding(1252)->GetChars(data, offset, length));
			}
			catch (Exception^) { /* code page not available */ }

			return L"";
		}

		/// <summary>
		/// Decodes ID3v2 text according to the encoding byte:
		///   0 = ISO-8859-1, 1 = UTF-16 with BOM, 2 = UTF-16 BE, 3 = UTF-8.
		/// Cuts the string at its null terminator (0x00 for single-byte
		/// encodings, 0x00 0x00 aligned to 2 for UTF-16). For UTF-8, trims
		/// 0..3 trailing bytes and rejects strings containing U+FFFD.
		/// Returns nullptr when the frame is empty or cannot be decoded.
		/// </summary>
		static String^ DecodeId3Text(array<Byte>^ data, int offset, int length, Byte encoding)
		{
			if (length <= 0) return nullptr;

			// For single-byte encodings, cut at the first NUL.
			// For UTF-16, cut at the first 0x00 0x00 pair (aligned to 2).
			int realLen = length;
			if (encoding == 0 || encoding == 3)
			{
				for (int i = 0; i < length; i++)
				{
					if (data[offset + i] == 0) { realLen = i; break; }
				}
			}
			else
			{
				for (int i = 0; i + 1 < length; i += 2)
				{
					if (data[offset + i] == 0 && data[offset + i + 1] == 0) { realLen = i; break; }
				}
			}
			if (realLen <= 0) return nullptr;

			try
			{
				switch (encoding)
				{
				case 0: // ISO-8859-1
					return gcnew String(Encoding::GetEncoding(28591)->GetChars(data, offset, realLen));

				case 1: // UTF-16 with BOM (or LE without BOM)
					if (realLen >= 2)
					{
						bool be = (data[offset] == 0xFE && data[offset + 1] == 0xFF);
						bool le = (data[offset] == 0xFF && data[offset + 1] == 0xFE);
						if (be)
							return gcnew String(Encoding::BigEndianUnicode->GetChars(data, offset + 2, realLen - 2));
						if (le)
							return gcnew String(Encoding::Unicode->GetChars(data, offset + 2, realLen - 2));
						return gcnew String(Encoding::Unicode->GetChars(data, offset, realLen));
					}
					return nullptr;

				case 2: // UTF-16 BE without BOM
					return gcnew String(Encoding::BigEndianUnicode->GetChars(data, offset, realLen));

				case 3: // UTF-8 (strict, no U+FFFD)
					for (int trim = 0; trim < 4 && realLen - trim > 0; trim++)
					{
						try
						{
							UTF8Encoding^ strictUtf8 = StrictUtf8;
							String^ s = strictUtf8->GetString(data, offset, realLen - trim);
							if (s->IndexOf((wchar_t)0xFFFD) < 0)
								return s;
						}
						catch (Exception^) { /* try trimming */ }
					}
					return nullptr;

				default:
					return nullptr;
				}
			}
			catch (Exception^) { return nullptr; }
		}

		// =====================================================================
		//  PRIVATE - 4. FORMAT-SPECIFIC READERS
		// =====================================================================
		//
		// Sub-order: FLAC -> Ogg -> WAV -> AIFF -> W64 -> ID3v2 (shared).
		// Each reader is placed so that it only calls helpers defined ABOVE it
		// in the file, making the file readable top-to-bottom.

		// ---------------------------------------------------------------------
		//  4a. FLAC (native container)
		// ---------------------------------------------------------------------

		/// <summary>
		/// Reads Vorbis comments from a native FLAC container by locating
		/// the VORBIS_COMMENT metadata block (block type 4).
		/// </summary>
		static Dictionary<String^, String^>^ ReadFlacTags(String^ filePath)
		{
			Dictionary<String^, String^>^ tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			FileStream^ fs = nullptr;

			try
			{
				// Bypass BCL path normalization by using SafeFileHandle from CreateFileW
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return tags;

				array<Byte>^ magic = gcnew array<Byte>(4);
				if (ReadExact(fs, magic, 4) != 4)
					return tags;
				if (magic[0] != 'f' || magic[1] != 'L' || magic[2] != 'a' || magic[3] != 'C')
					return tags;

				while (true)
				{
					array<Byte>^ header = gcnew array<Byte>(4);
					if (ReadExact(fs, header, 4) != 4)
						break;

					bool isLast = (header[0] & 0x80) != 0;
					int blockType = header[0] & 0x7F;
					int blockLength = (header[1] << 16) | (header[2] << 8) | header[3];

					if (blockLength < 0 || blockLength > 0x1000000)
						break;

					if (blockType == 4)
					{
						array<Byte>^ block = gcnew array<Byte>(blockLength);
						if (ReadExact(fs, block, blockLength) != blockLength)
							break;

						ParseVorbisComment(block, tags);
						break;
					}
					else
					{
						if (blockLength > 0)
						{
							if (fs->CanSeek)
								fs->Seek(blockLength, SeekOrigin::Current);
							else
								SkipBytes(fs, blockLength);
						}
					}

					if (isLast)
						break;
				}
			}
			catch (Exception^)
			{
				// swallow
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}

			return tags;
		}

		// ---------------------------------------------------------------------
		//  4b. Ogg (Vorbis / FLAC / Opus / Speex)
		// ---------------------------------------------------------------------

		/// <summary>
		/// Reads tags from an Ogg container: Vorbis, FLAC, Opus, Speex.
		/// Locates the identification header to detect the codec, then
		/// reads the comment header packet and parses the Vorbis comment.
		/// </summary>
		static Dictionary<String^, String^>^ ReadOggTags(String^ filePath)
		{
			Dictionary<String^, String^>^ tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			FileStream^ fs = nullptr;

			try
			{
				// Bypass BCL path normalization by using SafeFileHandle from CreateFileW
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return tags;

				// --- 1. Read first packet, get codec from identification header
				array<Byte>^ firstPacket = nullptr;
				int codec = 0; // 1=Vorbis, 2=FLAC, 3=Opus, 4=Speex

				if (!ReadOggPacket(fs, firstPacket, false))
					return tags;
				if (firstPacket == nullptr || firstPacket->Length < 7)
					return tags;

				// Vorbis identification: \x01 "vorbis"
				if (firstPacket[0] == 0x01 &&
					firstPacket[1] == 'v' && firstPacket[2] == 'o' &&
					firstPacket[3] == 'r' && firstPacket[4] == 'b' &&
					firstPacket[5] == 'i' && firstPacket[6] == 's')
				{
					codec = 1;
				}
				// Ogg FLAC identification: \x7F "FLAC" + version + header count + "fLaC" + STREAMINFO
				else if (firstPacket[0] == 0x7F &&
					firstPacket[1] == 'F' && firstPacket[2] == 'L' &&
					firstPacket[3] == 'A' && firstPacket[4] == 'C')
				{
					codec = 2;
				}
				else if (firstPacket->Length >= 8 &&
					firstPacket[0] == 'O' && firstPacket[1] == 'p' &&
					firstPacket[2] == 'u' && firstPacket[3] == 's' &&
					firstPacket[4] == 'H' && firstPacket[5] == 'e' &&
					firstPacket[6] == 'a' && firstPacket[7] == 'd')
				{
					codec = 3;
				}
				else if (firstPacket->Length >= 8 &&
					firstPacket[0] == 'S' && firstPacket[1] == 'p' &&
					firstPacket[2] == 'e' && firstPacket[3] == 'e' &&
					firstPacket[4] == 'x' && firstPacket[5] == ' ' &&
					firstPacket[6] == ' ' && firstPacket[7] == ' ')
				{
					codec = 4;
				}
				else
				{
					return tags; // unknown codec, give up
				}

				// --- 2. Read second packet (comment header)
				array<Byte>^ commentPacket = nullptr;
				if (!ReadOggPacket(fs, commentPacket, false))
					return tags;
				if (commentPacket == nullptr || commentPacket->Length < 7)
					return tags;

				// --- 3. Validate comment header magic and locate Vorbis comment payload
				int payloadOffset = 0;
				if (codec == 1) // Vorbis: \x03 "vorbis"
				{
					if (!(commentPacket[0] == 0x03 &&
						commentPacket[1] == 'v' && commentPacket[2] == 'o' &&
						commentPacket[3] == 'r' && commentPacket[4] == 'b' &&
						commentPacket[5] == 'i' && commentPacket[6] == 's'))
						return tags;
					payloadOffset = 7;
				}
				else if (codec == 2)
				{
					if (commentPacket[0] == 0x84 || commentPacket[0] == 0x04)
					{
						if (commentPacket->Length < 4)
							return tags;
						payloadOffset = 4;
					}
					else
					{
						return tags;
					}
				}
				else if (codec == 3)
				{
					if (!(commentPacket[0] == 'O' && commentPacket[1] == 'p' &&
						commentPacket[2] == 'u' && commentPacket[3] == 's' &&
						commentPacket[4] == 'T' && commentPacket[5] == 'a' &&
						commentPacket[6] == 'g' && commentPacket[7] == 's'))
						return tags;
					payloadOffset = 8;
				}
				else if (codec == 4)
				{
					payloadOffset = 0;
				}

				// --- 4. Extract the Vorbis comment payload into a standalone array
				int payloadLen = commentPacket->Length - payloadOffset;
				if (payloadLen <= 0)
					return tags;

				array<Byte>^ payload = gcnew array<Byte>(payloadLen);
				Array::Copy(commentPacket, payloadOffset, payload, 0, payloadLen);
				ParseVorbisComment(payload, tags);
			}
			catch (Exception^)
			{
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}

			return tags;
		}

		/// <summary>
		/// Reads one complete Ogg packet (possibly spanning multiple pages)
		/// from the stream. If skipFirst is true, skips the first packet and
		/// returns the second one (used to reach the comment header).
		/// </summary>
		static bool ReadOggPacket(Stream^ s, array<Byte>^% outPacket, bool skipFirst)
		{
			outPacket = nullptr;
			int packetsToSkip = skipFirst ? 1 : 0;
			int packetsRead = 0;

			MemoryStream^ ms = gcnew MemoryStream();
			try
			{
				while (true)
				{
					array<Byte>^ pageHeader = gcnew array<Byte>(27);
					if (ReadExact(s, pageHeader, 27) != 27)
						return false;

					if (!(pageHeader[0] == 'O' && pageHeader[1] == 'g' &&
						pageHeader[2] == 'g' && pageHeader[3] == 'S'))
						return false;

					int pageSegments = pageHeader[26];
					if (pageSegments <= 0)
						return false;

					array<Byte>^ segTable = gcnew array<Byte>(pageSegments);
					if (ReadExact(s, segTable, pageSegments) != pageSegments)
						return false;

					int pageDataLen = 0;
					for (int i = 0; i < pageSegments; i++)
						pageDataLen += segTable[i];

					array<Byte>^ pageData = gcnew array<Byte>(pageDataLen);
					if (pageDataLen > 0)
					{
						if (ReadExact(s, pageData, pageDataLen) != pageDataLen)
							return false;
					}

					int dataOffset = 0;
					for (int i = 0; i < pageSegments; i++)
					{
						int segLen = segTable[i];
						if (segLen > 0)
						{
							ms->Write(pageData, dataOffset, segLen);
							dataOffset += segLen;
						}

						if (segLen < 255)
						{
							packetsRead++;
							if (packetsRead > packetsToSkip)
							{
								outPacket = ms->ToArray();
								return true;
							}
							else
							{
								ms->SetLength(0);
							}
						}
					}
				}
			}
			finally
			{
				delete ms;
			}
		}

		/// <summary>
		/// Parses a raw Vorbis comment block (vendor string + key=value pairs)
		/// into the supplied dictionary. Vorbis keys are already in their
		/// canonical form (TITLE, ARTIST, ALBUM, ...), so no mapping is done.
		/// Keys are stored as-is; the dictionary is case-insensitive.
		/// First occurrence wins.
		/// </summary>
		static void ParseVorbisComment(array<Byte>^ block, Dictionary<String^, String^>^ tags)
		{
			int pos = 0;
			int len = block->Length;

			if (pos + 4 > len) return;
			int vendorLen = ReadUInt32LE(block, pos);
			pos += 4;
			if (vendorLen < 0 || pos + vendorLen > len) return;
			pos += vendorLen;

			if (pos + 4 > len) return;
			int commentCount = ReadUInt32LE(block, pos);
			pos += 4;
			if (commentCount < 0 || commentCount >(len - pos) / 4)
				return;

			UTF8Encoding^ utf8 = LosslessUtf8;

			for (int i = 0; i < commentCount; i++)
			{
				if (pos + 4 > len) break;
				int commentLen = ReadUInt32LE(block, pos);
				pos += 4;
				if (commentLen < 0 || pos + commentLen > len) break;

				String^ entry = utf8->GetString(block, pos, commentLen);
				pos += commentLen;

				if (String::IsNullOrEmpty(entry)) continue;

				int eq = entry->IndexOf('=');
				if (eq <= 0) continue;

				String^ key = entry->Substring(0, eq)->Trim();
				String^ value = entry->Substring(eq + 1)->Trim();

				if (key->Length == 0) continue;

				if (!tags->ContainsKey(key))
					tags->Add(key, value);
			}
		}

		// ---------------------------------------------------------------------
		//  4c. WAV (RIFF)
		// ---------------------------------------------------------------------

		/// <summary>
		/// Reads tags from a RIFF WAVE file. Both 'LIST'/'INFO' and 'id3 '
		/// chunks are read wherever they appear in the file. After parsing,
		/// ID3v2 values override INFO values for the same key, because ID3
		/// is usually richer (and is what MediaInfo shows first).
		/// </summary>
		static Dictionary<String^, String^>^ ReadWavTags(String^ filePath)
		{
			Dictionary<String^, String^>^ infoTags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			Dictionary<String^, String^>^ id3Tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);

			FileStream^ fs = nullptr;
			try
			{
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return infoTags;

				array<Byte>^ header = gcnew array<Byte>(12);
				if (ReadExact(fs, header, 12) != 12)
					return infoTags;

				if (!(header[0] == 'R' && header[1] == 'I' &&
					header[2] == 'F' && header[3] == 'F' &&
					header[8] == 'W' && header[9] == 'A' &&
					header[10] == 'V' && header[11] == 'E'))
					return infoTags;

				while (true)
				{
					array<Byte>^ chunkHeader = gcnew array<Byte>(8);
					if (ReadExact(fs, chunkHeader, 8) != 8)
						break;

					// Sanity: chunkId must be printable ASCII. If not, the stream
					// is desynchronised (typically because a previous chunk had a
					// wrong size). Stop instead of reading garbage forever.
					bool printable = true;
					for (int i = 0; i < 4; i++)
					{
						Byte b = chunkHeader[i];
						if (b < 0x20 || b > 0x7E) { printable = false; break; }
					}
					if (!printable) break;

					String^ chunkId = gcnew String(gcnew array<wchar_t> {
						(wchar_t)chunkHeader[0], (wchar_t)chunkHeader[1],
							(wchar_t)chunkHeader[2], (wchar_t)chunkHeader[3]
					});

					// Read size as unsigned; the RIFF spec uses uint32.
					unsigned int chunkSize = (unsigned int)ReadUInt32LE(chunkHeader, 4);

					// Chunks larger than 2 GiB are impossible in practice and
					// indicate a desynchronised stream. Bail out.
					if (chunkSize > 0x7FFFFFFFu) break;

					int pad = (int)(chunkSize & 1u);

					if (chunkId == "LIST")
					{
						array<Byte>^ listType = gcnew array<Byte>(4);
						if (ReadExact(fs, listType, 4) != 4)
							break;

						bool isInfo =
							listType[0] == 'I' && listType[1] == 'N' &&
							listType[2] == 'F' && listType[3] == 'O';

						if (isInfo)
						{
							int remaining = (int)chunkSize - 4;
							array<Byte>^ infoData = ReadBlock(fs, remaining);
							if (infoData == nullptr) break;
							ParseRiffInfoChunk(infoData, infoTags);
						}
						else
						{
							SkipBytes(fs, (int)chunkSize - 4);
						}
					}
					else if (chunkId == "id3 " || chunkId == "ID3 ")
					{
						array<Byte>^ id3Data = ReadBlock(fs, (int)chunkSize);
						if (id3Data == nullptr) break;
						ParseId3v2(id3Data, id3Tags);
					}
					else if (chunkId == "bext")
					{
						// Broadcast Wave Format: fixed-layout binary struct, no
						// user tags we care about. Skip.
						SkipBytes(fs, (int)chunkSize);
					}
					else if (chunkId == "iXML")
					{
						// iXML metadata (UTF-8 XML). Some BWF recorders store
						// track/project info here instead of LIST/INFO.
						array<Byte>^ xmlData = ReadBlock(fs, (int)chunkSize);
						if (xmlData == nullptr) break;
						ParseIXml(xmlData, infoTags);
					}
					else if (chunkId == "axml")
					{
						// Adobe XMP: not used for tag display.
						SkipBytes(fs, (int)chunkSize);
					}
					else
					{
						SkipBytes(fs, (int)chunkSize);
					}

					if (pad != 0) SkipBytes(fs, 1);
				}
			}
			catch (Exception^)
			{
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}

			// ID3 tags override INFO tags for the same key.
			for each (KeyValuePair<String^, String^> kv in id3Tags) {
				infoTags[kv.Key] = kv.Value;
			}
			return infoTags;
		}

		/// <summary>
		/// Parses a RIFF INFO chunk body into the tags dictionary,
		/// mapping native FourCC names to Vorbis-comment keys.
		/// INFO values are stored as null-terminated strings, traditionally
		/// in the system codepage. Decoding prefers UTF-8 and falls back
		/// to Windows-1252 (see DecodeAnsiOrUtf8).
		/// </summary>
		static void ParseRiffInfoChunk(array<Byte>^ data, Dictionary<String^, String^>^ tags)
		{
			int pos = 0;
			while (pos + 8 <= data->Length)
			{
				String^ fourcc = gcnew String(gcnew array<wchar_t> {
					(wchar_t)data[pos], (wchar_t)data[pos + 1],
						(wchar_t)data[pos + 2], (wchar_t)data[pos + 3]
				});

				int size = ReadUInt32LE(data, pos + 4);
				pos += 8;

				if (size < 0 || pos + size > data->Length)
					break;

				// RIFF INFO strings are null-terminated. The size field may
				// include the terminator and padding, so cut at the first NUL.
				int valueLen = 0;
				while (valueLen < size && data[pos + valueLen] != 0)
					valueLen++;

				if (valueLen > 0)
				{
					String^ value = DecodeAnsiOrUtf8(data, pos, valueLen)->Trim();
					if (value->Length > 0)
					{
						String^ key = MapInfoFourCc(fourcc);
						if (key != nullptr && !tags->ContainsKey(key))
							tags->Add(key, value);
					}
				}

				pos += size;
				if ((size & 1) != 0) pos++; // chunk padding
			}
		}

		/// <summary>
		/// Maps a RIFF INFO FourCC name to its Vorbis-comment key equivalent.
		/// Returns nullptr for unknown FourCCs.
		///
		/// IMPORTANT: callers MUST check for nullptr before passing the result
		/// to Dictionary::ContainsKey / Dictionary::Add — those throw
		/// ArgumentNullException on a null key.
		/// </summary>
		static String^ MapInfoFourCc(String^ fourcc)
		{
			// --- Standard RIFF INFO FourCCs ---
			if (fourcc == "INAM") return L"TITLE";
			if (fourcc == "IART") return L"ARTIST";
			if (fourcc == "IPRD") return L"ALBUM";
			if (fourcc == "ICRD") return L"DATE";
			if (fourcc == "ITRK" || fourcc == "IPRT" || fourcc == "TRCK")
				return L"TRACKNUMBER";
			if (fourcc == "IGNR") return L"GENRE";
			if (fourcc == "ICMT") return L"COMMENT";
			if (fourcc == "ICOP") return L"COPYRIGHT";
			if (fourcc == "IENG") return L"ENGINEER";
			if (fourcc == "ISFT") return L"ENCODER";
			if (fourcc == "ISBJ") return L"SUBJECT";
			if (fourcc == "ISRC") return L"ISRC";        // recording code, not source
			if (fourcc == "ITCH") return L"TECHNICIAN";
			if (fourcc == "IMUS") return L"COMPOSER";
			if (fourcc == "IBPM") return L"BPM";
			if (fourcc == "IALB") return L"ALBUM";
			if (fourcc == "ILNG") return L"LANGUAGE";
			if (fourcc == "IDIT") return L"DATE";
			if (fourcc == "ISRF") return L"SOURCE";

			// --- Non-standard FourCCs written by iTunes / MediaMonkey / dBpoweramp ---
			if (fourcc == "TSO2")          return L"ALBUMARTIST";
			if (fourcc == "TSOA")          return L"ALBUMSORT";
			if (fourcc == "TSOP")          return L"ARTISTSORT";
			if (fourcc == "TSOT")          return L"TITLESORT";
			if (fourcc == "TSOC")          return L"COMPOSERSORT";
			if (fourcc == "TMED")          return L"MEDIA";
			if (fourcc == "COUNTRY")       return L"COUNTRY";
			if (fourcc == "CATALOGNUMBER") return L"CATALOGNUMBER";
			if (fourcc == "URL")           return L"URL";
			if (fourcc == "IPUB")          return L"PUBLISHER";
			if (fourcc == "ICMS")          return L"COMMISSIONER";
			if (fourcc == "IKEY")          return L"KEYWORDS";
			if (fourcc == "ISGN")          return L"GENRE";
			if (fourcc == "TIT1")          return L"GROUPING";
			if (fourcc == "TIT3")          return L"SUBTITLE";
			if (fourcc == "TRSN")          return L"RADIOSTATION";
			if (fourcc == "TRSO")          return L"RADIOSTATIONOWNER";
			if (fourcc == "IRTD")          return L"RATING";

			return nullptr;
		}

		/// <summary>
		/// Minimal iXML (BWF) reader: extracts a few well-known elements
		/// (<TRACK><NAME>, <PROJECT>, <NOTE>, <SCENE>, <TAKE>,
		/// <SPEED><TIMECODE_RATE>) and maps them to Vorbis-style keys.
		/// Full iXML is XML; we use regex to stay dependency-light and
		/// avoid pulling System::Xml into every tag read.
		/// Values already present in the dictionary are not overwritten.
		/// </summary>
		static void ParseIXml(array<Byte>^ data, Dictionary<String^, String^>^ tags)
		{
			if (data == nullptr || data->Length == 0) return;

			String^ xml = DecodeAnsiOrUtf8(data, 0, data->Length);
			if (String::IsNullOrEmpty(xml)) return;

			Match^ m;

			m = Regex::Match(xml, L"<TRACK\\b[^>]*>.*?<NAME>([^<]*)</NAME>",
				RegexOptions::IgnoreCase | RegexOptions::Singleline);
			if (m->Success && !tags->ContainsKey(L"TITLE"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"TITLE", v);
			}

			m = Regex::Match(xml, L"<PROJECT>([^<]*)</PROJECT>", RegexOptions::IgnoreCase);
			if (m->Success && !tags->ContainsKey(L"ALBUM"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"ALBUM", v);
			}

			m = Regex::Match(xml, L"<NOTE>([^<]*)</NOTE>", RegexOptions::IgnoreCase);
			if (m->Success && !tags->ContainsKey(L"COMMENT"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"COMMENT", v);
			}

			m = Regex::Match(xml, L"<SCENE>([^<]*)</SCENE>", RegexOptions::IgnoreCase);
			if (m->Success && !tags->ContainsKey(L"SCENE"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"SCENE", v);
			}

			m = Regex::Match(xml, L"<TAKE>([^<]*)</TAKE>", RegexOptions::IgnoreCase);
			if (m->Success && !tags->ContainsKey(L"TAKE"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"TAKE", v);
			}

			m = Regex::Match(xml, L"<SPEED>\\s*<TIMECODE_RATE>([^<]*)</TIMECODE_RATE>",
				RegexOptions::IgnoreCase);
			if (m->Success && !tags->ContainsKey(L"TIMECODE_RATE"))
			{
				String^ v = m->Groups[1]->Value->Trim();
				if (v->Length > 0) tags->Add(L"TIMECODE_RATE", v);
			}
		}

		// ---------------------------------------------------------------------
		//  4d. AIFF
		// ---------------------------------------------------------------------

		/// <summary>
		/// Reads tags from an AIFF/AIFC file. Sources:
		///   1. Native NAME/AUTH/ANNO/(c) chunks (mapped to Vorbis keys)
		///   2. ID3 chunk (read wherever it appears; overrides native values
		///      for the same key)
		/// AIFF chunks are big-endian.
		/// </summary>
		static Dictionary<String^, String^>^ ReadAiffTags(String^ filePath)
		{
			Dictionary<String^, String^>^ nativeTags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			Dictionary<String^, String^>^ id3Tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);

			FileStream^ fs = nullptr;
			try
			{
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return nativeTags;

				array<Byte>^ header = gcnew array<Byte>(12);
				if (ReadExact(fs, header, 12) != 12)
					return nativeTags;

				if (!(header[0] == 'F' && header[1] == 'O' &&
					header[2] == 'R' && header[3] == 'M' &&
					header[8] == 'A' && header[9] == 'I' &&
					header[10] == 'F' && header[11] == 'F') &&
					!(header[8] == 'A' && header[9] == 'I' &&
						header[10] == 'F' && header[11] == 'C'))
					return nativeTags;

				while (true)
				{
					array<Byte>^ chunkHeader = gcnew array<Byte>(8);
					if (ReadExact(fs, chunkHeader, 8) != 8)
						break;

					String^ chunkId = gcnew String(gcnew array<wchar_t> {
						(wchar_t)chunkHeader[0], (wchar_t)chunkHeader[1],
							(wchar_t)chunkHeader[2], (wchar_t)chunkHeader[3]
					});

					unsigned int chunkSize = ReadUInt32BE(chunkHeader, 4);
					int pad = (int)(chunkSize & 1);

					// Chunk sizes that exceed the int range make every
					// (int)chunkSize cast below negative, which turns SkipBytes into a
					// silent no-op and degenerates the parse loop into an 8-byte
					// crawl. Seek past such a chunk as 64-bit instead of casting;
					// tag chunks stored after a huge SSND chunk remain reachable.
					if (chunkSize > 0x7FFFFFFFu) {
						fs->Seek((__int64)chunkSize, SeekOrigin::Current);
						if (pad != 0) SkipBytes(fs, 1);
						continue;
					}

					if (chunkId == "NAME" || chunkId == "AUTH" || chunkId == "ANNO")
					{
						array<Byte>^ data = ReadBlock(fs, (int)chunkSize);
						if (data == nullptr) break;

						int valueLen = data->Length;
						while (valueLen > 0 && data[valueLen - 1] == 0) valueLen--;
						if (valueLen > 0)
						{
							String^ value = DecodeAnsiOrUtf8(data, 0, valueLen)->Trim();
							if (value->Length > 0)
							{
								String^ key =
									chunkId == "NAME" ? L"TITLE" :
									chunkId == "AUTH" ? L"ARTIST" :
									L"COMMENT";
								if (!nativeTags->ContainsKey(key))
									nativeTags->Add(key, value);
							}
						}
					}
					else if (chunkId == "(c) ")
					{
						array<Byte>^ data = ReadBlock(fs, (int)chunkSize);
						if (data == nullptr) break;
						int valueLen = data->Length;
						while (valueLen > 0 && data[valueLen - 1] == 0) valueLen--;
						if (valueLen > 0)
						{
							String^ value = DecodeAnsiOrUtf8(data, 0, valueLen)->Trim();
							if (value->Length > 0 && !nativeTags->ContainsKey(L"COPYRIGHT"))
								nativeTags->Add(L"COPYRIGHT", value);
						}
					}
					else if (chunkId == "ID3 " || chunkId == "id3 ")
					{
						array<Byte>^ data = ReadBlock(fs, (int)chunkSize);
						if (data == nullptr) break;
						ParseId3v2(data, id3Tags);
					}
					else
					{
						SkipBytes(fs, (int)chunkSize);
					}

					if (pad != 0) SkipBytes(fs, pad);
				}
			}
			catch (Exception^)
			{
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}

			for each (KeyValuePair<String^, String^> kv in id3Tags) {
				nativeTags[kv.Key] = kv.Value;
			}
			return nativeTags;
		}

		// ---------------------------------------------------------------------
		//  4e. W64 (Sony Wave64)
		// ---------------------------------------------------------------------

		// RIFF / Wave64 chunk GUIDs (16 bytes each). Wave64 reuses the same
		// payload layout as RIFF but with GUID chunk IDs and 64-bit sizes.
		static array<Byte>^ GuidRiff() { return gcnew array<Byte>{ 0x72, 0x69, 0x66, 0x66, 0x2E, 0x91, 0xCF, 0x11, 0xA5, 0xD6, 0x28, 0xDB, 0x04, 0xC1, 0x00, 0x00 }; }
		static array<Byte>^ GuidWave() { return gcnew array<Byte>{ 0x77, 0x61, 0x76, 0x65, 0xF3, 0xAC, 0xD3, 0x11, 0x8C, 0xD1, 0x00, 0xC0, 0x4F, 0x8E, 0xDB, 0x8A }; }
		static array<Byte>^ GuidList() { return gcnew array<Byte>{ 0x6C, 0x69, 0x73, 0x74, 0x2E, 0x91, 0xCF, 0x11, 0xA5, 0xD6, 0x28, 0xDB, 0x04, 0xC1, 0x00, 0x00 }; }
		static array<Byte>^ GuidInfo() { return gcnew array<Byte>{ 0x69, 0x6E, 0x66, 0x6F, 0x2E, 0x91, 0xCF, 0x11, 0xA5, 0xD6, 0x28, 0xDB, 0x04, 0xC1, 0x00, 0x00 }; }
		static array<Byte>^ GuidId3() { return gcnew array<Byte>{ 0x69, 0x64, 0x33, 0x20, 0x2E, 0x91, 0xCF, 0x11, 0xA5, 0xD6, 0x28, 0xDB, 0x04, 0xC1, 0x00, 0x00 }; }

		static bool BytesEqual(array<Byte>^ a, int aOff, array<Byte>^ b, int len)
		{
			for (int i = 0; i < len; i++)
				if (a[aOff + i] != b[i]) return false;
			return true;
		}

		/// <summary>
		/// Reads tags from a Sony Wave64 file. Wave64 stores chunks with a
		/// 16-byte GUID and a 64-bit size (which includes the 24-byte header).
		/// We look for the same LIST/INFO and id3 chunks as RIFF WAV. Because
		/// Wave64 LIST/INFO payloads use the same FourCC layout as RIFF,
		/// ParseRiffInfoChunk() is reused unchanged.
		/// </summary>
		static Dictionary<String^, String^>^ ReadW64Tags(String^ filePath)
		{
			Dictionary<String^, String^>^ infoTags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			Dictionary<String^, String^>^ id3Tags = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);

			FileStream^ fs = nullptr;
			try
			{
				fs = OpenReadSafe(filePath);
				if (fs == nullptr) return infoTags;

				// Wave64 header: 'riff' GUID (16) + size (8) + 'wave' GUID (16).
				array<Byte>^ riffHeader = gcnew array<Byte>(40);
				if (ReadExact(fs, riffHeader, 40) != 40)
					return infoTags;

				if (!BytesEqual(riffHeader, 0, GuidRiff(), 16))
					return infoTags;
				if (!BytesEqual(riffHeader, 24, GuidWave(), 16))
					return infoTags;

				while (true)
				{
					array<Byte>^ chunkHeader = gcnew array<Byte>(24);
					if (ReadExact(fs, chunkHeader, 24) != 24)
						break;

					unsigned __int64 chunkSize = ReadUInt64LE(chunkHeader, 16);
					if (chunkSize < 24) break;

					// Wave64 sizes are 64-bit and legal files may exceed 2 GiB.
					// A plain (int) cast truncates such sizes and SkipBytes becomes a
					// no-op, so the loop crawls through multi-gigabyte payloads. Skip
					// oversized chunks with a 64-bit seek; the next header read then
					// hits EOF and stops the loop cleanly.
					//
					// The comparison must stay UNSIGNED: a signed cast of a corrupt
					// chunkSize larger than Int64::MaxValue turns the value negative,
					// the guard would silently pass it and the (int) cast below would
					// truncate it unpredictably. With chunkSize >= 24 guaranteed by
					// the check above, the unsigned subtraction cannot underflow.
					if (chunkSize - 24 > 0x7FFFFFFFull) {
						// Clamp the seek offset: for a corrupt chunkSize close to
						// 2^64 the raw value does not fit into __int64 either, and
						// a negative seek would move the position backwards.
						unsigned __int64 rawSkip = chunkSize - 24;
						__int64 skip = (rawSkip <= 0x7FFFFFFFFFFFFFFFull)
							? (__int64)rawSkip
							: (__int64)0x7FFFFFFFFFFFFFFFll;
						fs->Seek(skip, SeekOrigin::Current);
					}
					else {
						int payloadSize = (int)(chunkSize - 24);

						if (BytesEqual(chunkHeader, 0, GuidList(), 16))
						{
							array<Byte>^ listType = gcnew array<Byte>(16);
							if (ReadExact(fs, listType, 16) != 16)
								break;

							if (BytesEqual(listType, 0, GuidInfo(), 16))
							{
								int remaining = payloadSize - 16;
								array<Byte>^ infoData = ReadBlock(fs, remaining);
								if (infoData == nullptr) break;
								ParseRiffInfoChunk(infoData, infoTags);
							}
							else
							{
								SkipBytes(fs, payloadSize - 16);
							}
						}
						else if (BytesEqual(chunkHeader, 0, GuidId3(), 16))
						{
							array<Byte>^ data = ReadBlock(fs, payloadSize);
							if (data == nullptr) break;
							ParseId3v2(data, id3Tags);
						}
						else
						{
							SkipBytes(fs, payloadSize);
						}
					}

					// Wave64 requires chunk data to be 8-byte aligned: every chunk
					// footprint (24-byte GUID header + payload) is padded up to a
					// multiple of 8. Legal files already store sizes that are
					// multiples of 8, so pad is 0 and this seek is a no-op for them.
					// For non-conforming files with an odd payload length this skip
					// keeps the next chunk header read aligned instead of drifting.
					// Every branch above ends exactly at the end of the unpadded
					// chunk, so a single tail skip covers all paths.
					unsigned __int64 rem = chunkSize % 8;
					if (rem != 0)
						SkipBytes(fs, (int)(8 - rem));
				}
			}
			catch (Exception^)
			{
			}
			finally
			{
				if (fs != nullptr) delete fs;
			}

			for each (KeyValuePair<String^, String^> kv in id3Tags) {
				infoTags[kv.Key] = kv.Value;
			}
			return infoTags;
		}

		// ---------------------------------------------------------------------
		//  4f. ID3v2 (shared by WAV / AIFF / W64)
		// ---------------------------------------------------------------------

		/// <summary>
		/// Minimal ID3v2.2 / v2.3 / v2.4 parser. Supports uncompressed,
		/// unencrypted text frames (T***) and COMM/USLT. Unknown frames are
		/// skipped (mapped to nullptr before any dictionary lookup).
		///
		/// Handles tag-level unsynchronisation for v2.2 / v2.3 and frame-level
		/// unsynchronisation for v2.4. Frame flags are decoded per version:
		/// compression and encryption cause the frame to be skipped; grouping
		/// identity and the v2.4 data length indicator are stripped from the
		/// payload. The frame position and the payload window are tracked
		/// separately so that stripping/unsynchronisation does not desync the
		/// frame loop.
		///
		/// Limitations: the v2.4 footer flag is not interpreted. It does not
		/// affect tag parsing because the frame loop is bounded by tagSize;
		/// it would only matter to a caller that needs the audio offset.
		/// </summary>
		static void ParseId3v2(array<Byte>^ data, Dictionary<String^, String^>^ tags)
		{
			if (data == nullptr || data->Length < 10) return;
			if (data[0] != 'I' || data[1] != 'D' || data[2] != '3') return;

			Byte version = data[3];
			if (version < 2 || version > 4) return;

			Byte flags = data[5];

			// 28-bit synchsafe tag size (excluding the 10-byte header).
			int tagSize =
				((int)(data[6] & 0x7F) << 21) |
				((int)(data[7] & 0x7F) << 14) |
				((int)(data[8] & 0x7F) << 7) |
				((int)(data[9] & 0x7F));

			int totalSize = tagSize + 10;
			if (totalSize > data->Length) totalSize = data->Length;
			// --- Tag-level unsynchronisation (v2.2 / v2.3) ---
			//
			// In v2.4 unsynchronisation is declared per frame, so the tag-level
			// flag is NOT undone here - doing both would corrupt the payload.
			// The 10-byte tag header itself is never unsynchronised.
			if (version < 4 && (flags & 0x80) != 0)
			{
				array<Byte>^ clean = gcnew array<Byte>(totalSize);
				Array::Copy(data, 0, clean, 0, 10);
				int w = 10;
				for (int r = 10; r < totalSize; r++)
				{
					Byte b = data[r];
					clean[w++] = b;
					// Reverse byte stuffing: FF 00 -> FF.
					if (b == 0xFF && r + 1 < totalSize && data[r + 1] == 0x00) r++;
				}
				data = clean;
				totalSize = w;
			}
			int pos = 10;

			// Extended header.
			if ((flags & 0x40) != 0 && version >= 3)
			{
				if (pos + 4 > totalSize) return;
				int extSize = version == 4
					? (((int)(data[pos] & 0x7F) << 21) |
						((int)(data[pos + 1] & 0x7F) << 14) |
						((int)(data[pos + 2] & 0x7F) << 7) |
						((int)(data[pos + 3] & 0x7F)))
					: (((int)data[pos] << 24) | ((int)data[pos + 1] << 16) |
						((int)data[pos + 2] << 8) | (int)data[pos + 3]);
				pos += (version == 4) ? extSize : (extSize + 4);
			}

			int headerLen = (version == 2) ? 6 : 10;

			while (pos + headerLen <= totalSize)
			{
				String^ frameId;
				int frameSize;

				if (version == 2)
				{
					frameId = gcnew String(gcnew array<wchar_t> {
						(wchar_t)data[pos], (wchar_t)data[pos + 1], (wchar_t)data[pos + 2]
					});
					frameSize =
						((int)data[pos + 3] << 16) |
						((int)data[pos + 4] << 8) |
						(int)data[pos + 5];
				}
				else
				{
					frameId = gcnew String(gcnew array<wchar_t> {
						(wchar_t)data[pos], (wchar_t)data[pos + 1],
							(wchar_t)data[pos + 2], (wchar_t)data[pos + 3]
					});
					frameSize = version == 4
						? (((int)(data[pos + 4] & 0x7F) << 21) |
							((int)(data[pos + 5] & 0x7F) << 14) |
							((int)(data[pos + 6] & 0x7F) << 7) |
							((int)(data[pos + 7] & 0x7F)))
						: (((int)data[pos + 4] << 24) | ((int)data[pos + 5] << 16) |
							((int)data[pos + 6] << 8) | (int)data[pos + 7]);
				}

				if (frameId->Length == 0 || frameId[0] == '\0') break;
				if (frameSize <= 0 || pos + headerLen + frameSize > totalSize) break;

				// Payload window. It is shifted (group id / data length indicator)
				// or replaced (unsynchronisation) below, so it must be tracked
				// separately from the frame position used to advance 'pos'.
				array<Byte>^ frameData = data;
				int frameOff = pos + headerLen;
				int frameLen = frameSize;
				bool skip = false;
				if (version == 3)
				{
					// v2.3 frame flags, second byte: %ijk00000
					//   i (0x80) = compression
					//   j (0x40) = encryption
					//   k (0x20) = grouping identity
					Byte f2 = data[pos + 9];
					if ((f2 & 0x80) != 0) skip = true;   // compression
					if ((f2 & 0x40) != 0) skip = true;   // encryption
					if (!skip && (f2 & 0x20) != 0)
					{
						// One group identifier byte precedes the frame content.
						if (frameLen < 1) skip = true;
						else { frameOff += 1; frameLen -= 1; }
					}
				}
				else if (version == 4)
				{
					// v2.4 frame flags, second byte: %0h00kmnp
					//   h (0x40) = grouping identity
					//   k (0x08) = compression
					//   m (0x04) = encryption
					//   n (0x02) = unsynchronisation
					//   p (0x01) = data length indicator
					Byte f2 = data[pos + 9];
					if ((f2 & 0x08) != 0) skip = true;   // compression
					if ((f2 & 0x04) != 0) skip = true;   // encryption
					// Undo frame-level unsynchronisation FIRST: the group byte
					// and the data length indicator are part of the encoded data.
					if (!skip && (f2 & 0x02) != 0)
					{
						array<Byte>^ clean = gcnew array<Byte>(frameLen);
						int w = 0;
						int end = frameOff + frameLen;
						for (int r = frameOff; r < end; r++)
						{
							Byte b = data[r];
							clean[w++] = b;
							// Reverse byte stuffing: FF 00 -> FF.
							if (b == 0xFF && r + 1 < end && data[r + 1] == 0x00) r++;
						}
						frameData = clean;
						frameOff = 0;
						frameLen = w;
					}
					if (!skip && (f2 & 0x40) != 0)
					{
						// One group identifier byte precedes the frame content.
						if (frameLen < 1) skip = true;
						else { frameOff += 1; frameLen -= 1; }
					}
					if (!skip && (f2 & 0x01) != 0)
					{
						// Four synchsafe bytes of original length precede the content.
						if (frameLen < 4) skip = true;
						else { frameOff += 4; frameLen -= 4; }
					}
				}

				// Map the frame ID to a Vorbis key FIRST. Unknown frames (TXXX,
				// APIC, PRIV, ...) yield nullptr and must be skipped BEFORE any
				// dictionary lookup, because Dictionary::ContainsKey(nullptr)
				// throws ArgumentNullException.
				String^ mappedKey = MapId3FrameToVorbisKey(frameId);

				if (!skip && mappedKey != nullptr && !tags->ContainsKey(mappedKey))
				{
					String^ value = ExtractId3Text(version, frameId, frameData, frameOff, frameLen);
					if (!String::IsNullOrEmpty(value))
						tags[mappedKey] = value;
				}

				// Advance by the ORIGINAL frame size: frameOff / frameLen may
				// have been shifted or replaced while decoding the payload.
				pos = pos + headerLen + frameSize;
			}
		}

		/// <summary>
		/// Maps an ID3v2 frame ID (TIT2, TPE1, ...) to its Vorbis-comment key.
		/// Supports v2.2 (3-char), v2.3/v2.4 (4-char) and the non-standard
		/// iTunes / MediaMonkey frames (TSO2, TMED, ...).
		/// Returns nullptr for unknown frames.
		///
		/// IMPORTANT: callers MUST check for nullptr before using the result
		/// as a dictionary key (ContainsKey / Add throw ArgumentNullException).
		/// </summary>
		static String^ MapId3FrameToVorbisKey(String^ frameId)
		{
			// --- v2.3 / v2.4 text frames ---
			if (frameId == "TIT2") return L"TITLE";
			if (frameId == "TPE1") return L"ARTIST";
			if (frameId == "TPE2") return L"ALBUMARTIST";
			if (frameId == "TALB") return L"ALBUM";
			if (frameId == "TYER" || frameId == "TDRC" || frameId == "TDOR") return L"DATE";
			if (frameId == "TRCK") return L"TRACKNUMBER";
			if (frameId == "TPOS") return L"DISCNUMBER";
			if (frameId == "TCON") return L"GENRE";
			if (frameId == "TCOM") return L"COMPOSER";
			if (frameId == "TENC") return L"ENCODER";
			if (frameId == "TSSE") return L"ENCODERSETTINGS";
			if (frameId == "TBPM") return L"BPM";
			if (frameId == "TPUB") return L"PUBLISHER";
			if (frameId == "TCOP") return L"COPYRIGHT";
			if (frameId == "TLAN") return L"LANGUAGE";
			if (frameId == "TEXT") return L"LYRICIST";
			if (frameId == "TIT1") return L"GROUPING";
			if (frameId == "TIT3") return L"SUBTITLE";
			if (frameId == "TKEY") return L"KEY";
			if (frameId == "TSRC") return L"ISRC";
			if (frameId == "TOAL") return L"ORIGINALALBUM";
			if (frameId == "TOPE") return L"ORIGINALARTIST";
			if (frameId == "TORY") return L"ORIGINALYEAR";

			// --- v2.2 text frames (same meaning, 3-character IDs) ---
			if (frameId == "TT2") return L"TITLE";
			if (frameId == "TP1") return L"ARTIST";
			if (frameId == "TP2") return L"ALBUMARTIST";
			if (frameId == "TAL") return L"ALBUM";
			if (frameId == "TYE") return L"DATE";
			if (frameId == "TRK") return L"TRACKNUMBER";
			if (frameId == "TPA") return L"DISCNUMBER";
			if (frameId == "TCO") return L"GENRE";
			if (frameId == "TCM") return L"COMPOSER";
			if (frameId == "TEN") return L"ENCODER";
			if (frameId == "TSS") return L"ENCODERSETTINGS";
			if (frameId == "TBP") return L"BPM";
			if (frameId == "TPB") return L"PUBLISHER";
			if (frameId == "TCR") return L"COPYRIGHT";
			if (frameId == "TLA") return L"LANGUAGE";
			if (frameId == "TXT") return L"LYRICIST";
			if (frameId == "TT1") return L"GROUPING";
			if (frameId == "TT3") return L"SUBTITLE";

			// --- Non-standard frames (iTunes / MediaMonkey) ---
			if (frameId == "TSO2") return L"ALBUMARTIST";
			if (frameId == "TSOA") return L"ALBUMSORT";
			if (frameId == "TSOP") return L"ARTISTSORT";
			if (frameId == "TSOT") return L"TITLESORT";
			if (frameId == "TSOC") return L"COMPOSERSORT";
			if (frameId == "TMED") return L"MEDIA";
			if (frameId == "TRSN") return L"RADIOSTATION";
			if (frameId == "TRSO") return L"RADIOSTATIONOWNER";

			// --- Non-text frames ---
			if (frameId == "COMM") return L"COMMENT";
			if (frameId == "COM")  return L"COMMENT";
			if (frameId == "USLT") return L"LYRICS";
			if (frameId == "ULT")  return L"LYRICS";

			return nullptr;
		}

		/// <summary>
		/// Extracts a text value from an ID3v2 text frame. The first byte is
		/// the encoding: 0=Latin1, 1=UTF-16 BOM, 2=UTF-16 BE (no BOM), 3=UTF-8.
		/// For COMM/USLT the value is at the end after language and description.
		/// </summary>
		static String^ ExtractId3Text(Byte version, String^ frameId, array<Byte>^ data, int offset, int size)
		{
			if (size <= 0 || offset + size > data->Length) return nullptr;
			if (!frameId->StartsWith(L"T") && frameId != "COMM" && frameId != "COM" &&
				frameId != "USLT" && frameId != "ULT")
				return nullptr;

			Byte enc = data[offset];
			int pos = offset + 1;

			if (frameId == "COMM" || frameId == "COM" || frameId == "USLT" || frameId == "ULT")
			{
				// language(3) + description(null-terminated) + text
				if (pos + 3 > offset + size) return nullptr;
				pos += 3;

				// Skip description.
				if (enc == 0 || enc == 3)
				{
					while (pos < offset + size && data[pos] != 0) pos++;
					if (pos < offset + size) pos++;
				}
				else
				{
					while (pos + 1 < offset + size &&
						!(data[pos] == 0 && data[pos + 1] == 0))
						pos += 2;
					pos += 2;
				}
			}

			if (pos > offset + size) return nullptr;
			return DecodeId3Text(data, pos, offset + size - pos, enc);
		}

		// =====================================================================
		//  PRIVATE - 5. ALBUM GROUPING HELPERS
		// =====================================================================

		/// <summary>
		/// Checks if a folder contains a complete multi-disc set based on DISCTOTAL/TOTALDISCS
		/// and the presence of all disc numbers from 1 to DISCTOTAL.
		/// </summary>
		static bool IsDiscSetComplete(List<String^>^ files, Dictionary<String^, Dictionary<String^, String^>^>^ tagCache)
		{
			int discTotal = 0;
			Dictionary<String^, bool>^ presentDiscs = gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);

			for each (String ^ f in files) {
				if (tagCache->ContainsKey(f)) {
					Dictionary<String^, String^>^ tags = tagCache[f];

					if (tags->ContainsKey(L"DISCTOTAL")) {
						Int32::TryParse(tags[L"DISCTOTAL"]->Trim(), discTotal);
					}
					else if (tags->ContainsKey(L"TOTALDISCS")) {
						Int32::TryParse(tags[L"TOTALDISCS"]->Trim(), discTotal);
					}

					if (tags->ContainsKey(L"DISCNUMBER")) {
						// Canonicalize BEFORE adding to dictionary.
						// This ensures "1" and "01" are treated as the same disc,
						// making the early exit check below mathematically sound.
						String^ key = CanonicalDiscKey(tags[L"DISCNUMBER"]);
						if (key->Length > 0) {
							presentDiscs[key] = true;
						}
					}
				}
			}

			// Single disc or no total specified: consider it complete by default.
			if (discTotal <= 1) {
				return true;
			}

			// Early exit: if we already found >= discTotal unique canonical disc numbers,
			// the set is complete. No need to check 1..discTotal explicitly.
			if (presentDiscs->Count >= discTotal) {
				return true;
			}

			// Fallback: explicitly check if all numbers from 1 to discTotal are present.
			for (int i = 1; i <= discTotal; i++) {
				if (!presentDiscs->ContainsKey(i.ToString())) {
					return false;
				}
			}

			return true;
		}

		/// <summary>
		/// Normalizes a track or disc number by extracting the numeric part
		/// before any '/' or '-' separator. Handles formats like "1/2", "01/02",
		/// "1-1", "10a", "A", "01". Returns the trimmed result, or empty string
		/// if input is null/empty.
		/// </summary>
		static String^ NormalizeTrackOrDiscNumber(String^ raw)
		{
			if (String::IsNullOrEmpty(raw)) return L"";
			raw = raw->Trim();

			// "1/2" → "1", "01/02" → "01", "1-1" → "1", "1.01" → "1"
			int slash = raw->IndexOf('/');
			if (slash > 0) raw = raw->Substring(0, slash);
			int dash = raw->IndexOf('-');
			if (dash > 0) raw = raw->Substring(0, dash);
			int dot = raw->IndexOf('.');
			if (dot > 0) raw = raw->Substring(0, dot);

			return raw->Trim();
		}

		/// <summary>
		/// Canonicalizes a disc number string for reliable comparison and grouping.
		/// Converts "1", "01", "1/2", "1-1" to "1". Non-numeric values ("A", "B", "I") remain as-is.
		/// </summary>
		static String^ CanonicalDiscKey(String^ raw)
		{
			if (String::IsNullOrEmpty(raw)) return L"";

			String^ clean = raw->Trim();

			// Handle "1/2" or "1-1" by taking the first part before the separator
			int sep1 = clean->IndexOf('/');
			int sep2 = clean->IndexOf('-');
			if (sep1 > 0) {
				clean = clean->Substring(0, sep1);
			}
			else if (sep2 > 0) {
				clean = clean->Substring(0, sep2);
			}

			clean = clean->Trim();

			// Parse to integer to remove leading zeros ("01" -> "1")
			int num = 0;
			if (Int32::TryParse(clean, num)) {
				return num.ToString();
			}

			// Fallback for non-numeric disc identifiers like "A", "B", "I"
			return clean;
		}

		/// <summary>
		/// Reads the best available album-artist value from a tag dictionary.
		/// Tries ALBUMARTIST, ALBUM ARTIST, ARTISTS, ARTIST, BAND in that order.
		/// Returns a lower-case string, or empty if none found.
		/// </summary>
		static String^ ExtractAlbumArtist(Dictionary<String^, String^>^ tags)
		{
			array<String^>^ keys = { L"ALBUMARTIST", L"ALBUM ARTIST", L"ARTISTS", L"ARTIST", L"BAND" };
			for each (String ^ k in keys) {
				if (tags->ContainsKey(k)) {
					String^ v = tags[k]->Trim();
					if (v->Length > 0) return v->ToLowerInvariant();
				}
			}
			return L"";
		}

		/// <summary>
		/// Reads ALBUM (normalised: trailing "(Disc N)" / "[CD N]" removed) and
		/// year (first 4 digits of DATE / ORIGINALDATE / YEAR / ORIGINALYEAR).
		/// Both outputs are lower-case; year is empty if not found.
		/// </summary>
		static void ParseAlbumDate(Dictionary<String^, String^>^ tags, String^% album, String^% year)
		{
			album = L"";
			year = L"";

			if (tags->ContainsKey(L"ALBUM")) {
				String^ v = tags[L"ALBUM"]->Trim();
				if (v->Length > 0) {
					album = v->ToLowerInvariant();
					album = Regex::Replace(
						album, L"\\s*[\\(\\[]\\s*(?:disc|cd)\\s+\\d+\\s*[\\)\\]]\\s*$", L"",
						RegexOptions::IgnoreCase);
					album = album->Trim();
				}
			}

			array<String^>^ dateKeys = { L"DATE", L"ORIGINALDATE", L"YEAR", L"ORIGINALYEAR" };
			for each (String ^ dk in dateKeys) {
				if (tags->ContainsKey(dk)) {
					String^ dv = tags[dk]->Trim();
					if (dv->Length >= 4) {
						Match^ m = Regex::Match(dv, L"^\\d{4}");
						if (m->Success) { year = m->Value; break; }
					}
				}
			}
		}

		/// <summary>
		/// Returns true if the given ALBUMARTIST value looks like a "various artists"
		/// marker (various, v/a, va, assorted artists, multiple artists).
		/// Input is expected to be lower-case already.
		/// </summary>
		static bool IsVariousArtists(String^ albumArtistValue)
		{
			if (String::IsNullOrEmpty(albumArtistValue)) return false;

			return albumArtistValue->Contains(L"various artists")
				|| albumArtistValue->Contains(L"various")
				|| albumArtistValue == L"v/a"
				|| albumArtistValue == L"va"
				|| albumArtistValue->Contains(L"assorted artists")
				|| albumArtistValue->Contains(L"multiple artists");
		}

		/// <summary>
		/// Builds a stable fingerprint of a disc based on the audio stream
		/// parameters of its files: (SampleRate, BitsPerSample, TotalSamples).
		/// The files are ordered by TRACKNUMBER (normalized, natural sort),
		/// otherwise by file name.
		///
		/// The fingerprint is only meaningful for files that contain a native
		/// FLAC STREAMINFO block. Anything else (WAV, AIFF, W64, Ogg FLAC)
		/// contributes "?" to the fingerprint, so two different non-FLAC discs
		/// will collide. This is intentional: the fingerprint exists only to
		/// distinguish sibling folder copies of native FLAC discs.
		///
		/// STREAMINFO results are cached in 'streamInfoCache' for the duration
		/// of a single GroupByTagsFromCache() call. A file that appears in
		/// multiple sibling folders (folder copy) is opened for STREAMINFO
		/// only once, not once per copy.
		/// </summary>
		static String^ BuildDiscSignature(List<String^>^ files, Dictionary<String^, Dictionary<String^, String^>^>^ tagCache, Dictionary<String^, FlacStreamInfo^>^ streamInfoCache)
		{
			List<String^>^ fileList = gcnew List<String^>(files);

			// Decide whether we can sort by TRACKNUMBER.
			bool allHaveTrackNumber = true;
			for each (String ^ f in fileList) {
				if (!tagCache->ContainsKey(f)) {
					allHaveTrackNumber = false;
					break;
				}
				Dictionary<String^, String^>^ tags = tagCache[f];
				if (!tags->ContainsKey(L"TRACKNUMBER") || String::IsNullOrEmpty(tags[L"TRACKNUMBER"]->Trim())) {
					allHaveTrackNumber = false;
					break;
				}
			}

			List<String^>^ orderedFiles;
			if (allHaveTrackNumber) {
				// Build parallel arrays: keys = normalized TRACKNUMBER, items = file path.
				// Normalize "1/11" → "1", "01" → "01", "10a" → "10a" so that
				// natural sort orders them correctly.
				int n = fileList->Count;
				array<String^>^ keys = gcnew array<String^>(n);
				array<String^>^ items = gcnew array<String^>(n);
				for (int i = 0; i < n; i++) {
					Dictionary<String^, String^>^ tags = tagCache[fileList[i]];
					keys[i] = NormalizeTrackOrDiscNumber(tags[L"TRACKNUMBER"]);
					items[i] = fileList[i];
				}

				// Natural sort: "2" < "10", "01" < "02" < "10", "10a" after "10".
				Array::Sort(keys, items, gcnew NaturalComparer());
				orderedFiles = gcnew List<String^>(items);
			}
			else {
				orderedFiles = fileList;
				orderedFiles->Sort(StringComparer::OrdinalIgnoreCase);
			}

			StringBuilder^ sb = gcnew StringBuilder();
			for each (String ^ f in orderedFiles) {
				FlacStreamInfo^ si = nullptr;
				if (streamInfoCache != nullptr && streamInfoCache->ContainsKey(f)) {
					si = streamInfoCache[f];
				}
				else {
					si = ReadStreamInfo(f);
					if (streamInfoCache != nullptr) {
						streamInfoCache[f] = si;
					}
				}

				if (si == nullptr) {
					sb->Append(L"?;");
				}
				else {
					sb->Append(si->SampleRate);
					sb->Append(L"/");
					sb->Append(si->BitsPerSample);
					sb->Append(L"/");
					sb->Append(si->TotalSamples);
					sb->Append(L";");
				}
			}

			return sb->ToString();
		}

		// =====================================================================
		//  PRIVATE - 6. PARALLEL TAG READING
		// =====================================================================

		// Shared state of the current parallel tag-read batch. TagReader is driven
		// from the UI thread only (one operation at a time), so at most one batch
		// is active and static state is safe. Do NOT start two parallel tag reads
		// concurrently.
		static int _batchInProgress = 0;
		static List<String^>^ _batchFiles;
		static array<Dictionary<String^, String^>^>^ _batchResults;

		/// <summary>
		/// Body of the parallel loop: reads tags of one file into
		/// _batchResults[index]. C++/CLI cannot convert a lambda into a managed
		/// System::Action delegate, so the loop body must be a named method.
		/// A per-file failure never aborts the batch; it yields an empty tag set.
		/// </summary>
		static void ReadBatchItem(int index)
		{
			try
			{
				Dictionary<String^, String^>^ tags = ReadTags(_batchFiles[index]);
				_batchResults[index] = (tags != nullptr)
					? tags
					: gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			}
			catch (Exception^)
			{
				// Ensure the slot is never left as nullptr even if ReadTags throws.
				_batchResults[index] = gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
			}
		}

		/// <summary>
		/// Reads tags of every file in 'files' and returns an array aligned with
		/// 'files' (result[i] holds the tags of files[i]). Uses Parallel::For when
		/// UseParallelTagReading is true and there is more than one file; otherwise
		/// reads sequentially. result[i] is never null (empty dictionary on error).
		/// </summary>
		static array<Dictionary<String^, String^>^>^ ReadTagsBatch(List<String^>^ files)
		{
			int n = (files == nullptr) ? 0 : files->Count;
			array<Dictionary<String^, String^>^>^ results = gcnew array<Dictionary<String^, String^>^>(n);

			if (!UseParallelTagReading || n <= 1)
			{
				for (int i = 0; i < n; i++) {
					Dictionary<String^, String^>^ tags = ReadTags(files[i]);
					results[i] = (tags != nullptr)
						? tags
						: gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				}
				return results;
			}

			// Protect against reentrancy: if a batch is already in progress, 
			// fall back to sequential reading to avoid corrupting static state.
			if (System::Threading::Interlocked::CompareExchange(_batchInProgress, 1, 0) != 0)
			{
				for (int i = 0; i < n; i++) {
					Dictionary<String^, String^>^ tags = ReadTags(files[i]);
					results[i] = (tags != nullptr)
						? tags
						: gcnew Dictionary<String^, String^>(StringComparer::OrdinalIgnoreCase);
				}
				return results;
			}

			try
			{
				_batchFiles = files;
				_batchResults = results;
				System::Threading::Tasks::Parallel::For(0, n, gcnew Action<int>(&TagReader::ReadBatchItem));
			}
			finally
			{
				_batchFiles = nullptr;
				_batchResults = nullptr;
				System::Threading::Interlocked::Exchange(_batchInProgress, 0);
			}
			return results;
		}
	};

}
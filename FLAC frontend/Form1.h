#pragma once

// 1. Core Win32 first: shell headers depend on its types (HRESULT, GUID, IUnknown, etc.)
#include <crtdefs.h>
#include <windows.h>

// 2. Undefine BCL-colliding macros before pulling in managed headers
#undef GetTempPath

// 3. Shell API
//    shlobj.h already includes ShObjIdl.h and ShTypes.h internally,
//    but include them explicitly here so IntelliSense sees them
//    up-front and does not append them at the end of the file.
#include <ShObjIdl.h>
#include <ShTypes.h>
#include <shlobj.h>

// 4. Link libraries needed by the native calls in ExtractPathsFromShellIdList:
#pragma comment(lib, "shell32.lib") // shell32 -> SHGetDesktopFolder, SHGetPathFromIDListW
#pragma comment(lib, "shlwapi.lib") // shlwapi -> StrRetToBufW
#pragma comment(lib, "ole32.lib")   // ole32   -> CoTaskMemFree, COM infrastructure

// 5. Managed project headers
#include "Advanced_options.h"
#include "CommandLineHelp.h"
#include "Preferences.h"
#include "TagReader.h"
#include "TagViewer.h"

namespace FLACfrontend {

	using namespace System;
	using namespace System::Diagnostics;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Collections::Generic;
	using namespace System::IO;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace System::Threading;
	using namespace System::Net;

	/// <summary>
	/// Summary for Form1
	///
	/// WARNING: If you change the name of this class, you will need to change the
	///          'Resource File Name' property for the managed resource compiler tool
	///          associated with all .resx files this class depends on.  Otherwise,
	///          the designers will not be able to interact properly with localized
	///          resources associated with this form.
	/// </summary>
	public ref class Form1 : public System::Windows::Forms::Form
	{

	public:
		Form1(void)
		{
			InitializeComponent();
			this->AdvDialog = (gcnew Advanced_options());
			this->PreferencesDialog = gcnew Preferences();
			this->programVersion = "2.2 build 20260913";
			this->ignoredVersion = nullptr;
			this->isCheckingForUpdate = false;
			this->isManualUpdateCheck = false;
			this->loadedFilePaths = gcnew Dictionary<String^, int>(StringComparer::OrdinalIgnoreCase);
			this->lastOutputDirectory = nullptr;

			PreferencesDialog->numericUpDownCommandLineHistoryLimit->ValueChanged += gcnew System::EventHandler(this, &Form1::numericUpDownCommandLineHistoryLimit_ValueChanged);
			PreferencesDialog->checkBoxSaveCommandLineHistory->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxSaveCommandLineHistory_CheckedChanged);
			PreferencesDialog->ShowViewTagsButtonChanged += gcnew System::EventHandler(this, &Form1::Preferences_ShowViewTagsButtonChanged);
		}

		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~Form1()
		{
			if (components)
			{
				delete components;
			}
		}

	private: System::Windows::Forms::ListBox^ lstFiles;
	protected:

	private: System::Windows::Forms::Button^ btnAdd;
	private: System::Windows::Forms::Button^ btnRemove;
	private: System::Windows::Forms::Button^ btnClear;
	private: System::Windows::Forms::OpenFileDialog^ dlgAddFile;
	private: System::Windows::Forms::GroupBox^ gbEncoding;

	private: System::Windows::Forms::TextBox^ textLevel;
	private: System::Windows::Forms::Label^ lblLevel;

	private: System::Windows::Forms::TrackBar^ tbLevel;
	private: System::Windows::Forms::CheckBox^ chkReplayGainAlbum;

	private: System::Windows::Forms::CheckBox^ chkReplayGain;
	private: System::Windows::Forms::CheckBox^ chkVerify;
	private: System::Windows::Forms::FolderBrowserDialog^ dlgOutputDirectory;
	private: System::Windows::Forms::GroupBox^ gbOutputDir;

	private: System::Windows::Forms::Button^ btnSelectDirectory;
	private: System::Windows::Forms::TextBox^ txtOutputDirectory;
	private: System::Windows::Forms::Button^ btnOutputDirSameAsInput;

	private: System::Windows::Forms::Button^ btnEncode;
	private: System::Windows::Forms::Button^ btnDecode;
	private: System::Windows::Forms::Button^ btnTest;
	private: System::Windows::Forms::Button^ btnFingerprint;
	private: System::Windows::Forms::Button^ btnExit;

	private: System::Windows::Forms::GroupBox^ gbGeneral;

	private: System::Windows::Forms::CheckBox^ chkOggFlac;

	private: System::Windows::Forms::CheckBox^ chkDeleteInput;
	private: System::Windows::Forms::CheckBox^ chkKeepForeign;
	private: System::Windows::Forms::GroupBox^ gbDecoding;
	private: System::Windows::Forms::CheckBox^ chkDecodeThroughErrors;

	private: System::Windows::Forms::Button^ btnHelp;

	private: System::Windows::Forms::Button^ btnAdvanced;
	private: System::Windows::Forms::Button^ buttonPreferences;

	private: Advanced_options^ AdvDialog;
	private: Preferences^ PreferencesDialog;
	private: System::Windows::Forms::ToolTip^ ttHelp;
	private: System::Windows::Forms::Button^ btnAbout;

	private: System::Windows::Forms::GroupBox^ groupBoxAdditionalOptions;
	private: System::Windows::Forms::TextBox^ textBoxR;
	private: System::Windows::Forms::TrackBar^ trackBarR;
	private: System::Windows::Forms::CheckBox^ checkBoxOptionR;
	private: System::Windows::Forms::CheckBox^ checkBoxNoPadding;
	private: System::Windows::Forms::TextBox^ textBoxMT;
	private: System::Windows::Forms::TextBox^ textBoxPrefixUser;
	private: System::Windows::Forms::CheckBox^ checkBoxOptionP;
	private: System::Windows::Forms::CheckBox^ checkBoxAddPrefix;
	private: System::Windows::Forms::CheckBox^ checkBoxOverwrite;
	private: System::Windows::Forms::CheckBox^ checkBoxOptionE;
	private: System::Windows::Forms::CheckBox^ checkBoxOptionMT;
	public: System::Windows::Forms::CheckBox^ chkIgnoreChunkSize;
	private: System::Windows::Forms::GroupBox^ grpbCuesheet;
	public: System::Windows::Forms::TextBox^ txtCuesheet;
	private: System::Windows::Forms::Button^ btnCueSheet;
	private: System::Windows::Forms::GroupBox^ grpbExtraOptions;
	public: System::Windows::Forms::ComboBox^ comboBoxCommandLine;
	private: System::Windows::Forms::Button^ btnCommandHelp;
	private: System::Windows::Forms::CheckBox^ checkCuesheet;
	private: System::Windows::Forms::Button^ buttonClearCuesheet;
	private: System::Windows::Forms::CheckBox^ checkCommandLine;
	private: System::Windows::Forms::Button^ buttonClearCommandLine;
	private: System::Windows::Forms::OpenFileDialog^ openCueSheet;
	private: System::Windows::Forms::CheckBox^ checkBoxExactRice;
	private: System::Windows::Forms::CheckBox^ checkBoxRiceParameterSearch;

	private: System::ComponentModel::IContainer^ components;
	private: String^ programVersion;
	private: System::Windows::Forms::RadioButton^ radioButtonReplayGainAlbum_By_List;
	private: System::Windows::Forms::RadioButton^ radioButtonReplayGainAlbum_By_Folder;
	private: System::Windows::Forms::RadioButton^ radioButtonReplayGainAlbum_By_Tags;
	private: String^ ignoredVersion;
	private: bool isCheckingForUpdate;
	private: bool isManualUpdateCheck;

	private: System::Windows::Forms::Button^ btnViewTags;
	private: String^ lastOutputDirectory;

	private: System::Collections::Generic::Dictionary<String^, int>^ loadedFilePaths;

	protected:

	private:
		/// <summary>
		/// Required designer variable.
		/// </summary>


#pragma region Windows Form Designer generated code
/// <summary>
/// Required method for Designer support - do not modify
/// the contents of this method with the code editor.
/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(Form1::typeid));
			this->lstFiles = (gcnew System::Windows::Forms::ListBox());
			this->btnAdd = (gcnew System::Windows::Forms::Button());
			this->btnRemove = (gcnew System::Windows::Forms::Button());
			this->btnClear = (gcnew System::Windows::Forms::Button());
			this->dlgAddFile = (gcnew System::Windows::Forms::OpenFileDialog());
			this->gbEncoding = (gcnew System::Windows::Forms::GroupBox());
			this->radioButtonReplayGainAlbum_By_Tags = (gcnew System::Windows::Forms::RadioButton());
			this->radioButtonReplayGainAlbum_By_Folder = (gcnew System::Windows::Forms::RadioButton());
			this->radioButtonReplayGainAlbum_By_List = (gcnew System::Windows::Forms::RadioButton());
			this->chkReplayGainAlbum = (gcnew System::Windows::Forms::CheckBox());
			this->chkReplayGain = (gcnew System::Windows::Forms::CheckBox());
			this->chkVerify = (gcnew System::Windows::Forms::CheckBox());
			this->textLevel = (gcnew System::Windows::Forms::TextBox());
			this->lblLevel = (gcnew System::Windows::Forms::Label());
			this->tbLevel = (gcnew System::Windows::Forms::TrackBar());
			this->dlgOutputDirectory = (gcnew System::Windows::Forms::FolderBrowserDialog());
			this->gbOutputDir = (gcnew System::Windows::Forms::GroupBox());
			this->txtOutputDirectory = (gcnew System::Windows::Forms::TextBox());
			this->btnSelectDirectory = (gcnew System::Windows::Forms::Button());
			this->btnOutputDirSameAsInput = (gcnew System::Windows::Forms::Button());
			this->checkBoxOverwrite = (gcnew System::Windows::Forms::CheckBox());
			this->btnEncode = (gcnew System::Windows::Forms::Button());
			this->btnDecode = (gcnew System::Windows::Forms::Button());
			this->btnTest = (gcnew System::Windows::Forms::Button());
			this->btnFingerprint = (gcnew System::Windows::Forms::Button());
			this->btnExit = (gcnew System::Windows::Forms::Button());
			this->gbGeneral = (gcnew System::Windows::Forms::GroupBox());
			this->chkKeepForeign = (gcnew System::Windows::Forms::CheckBox());
			this->chkOggFlac = (gcnew System::Windows::Forms::CheckBox());
			this->chkDeleteInput = (gcnew System::Windows::Forms::CheckBox());
			this->gbDecoding = (gcnew System::Windows::Forms::GroupBox());
			this->chkDecodeThroughErrors = (gcnew System::Windows::Forms::CheckBox());
			this->btnHelp = (gcnew System::Windows::Forms::Button());
			this->btnAdvanced = (gcnew System::Windows::Forms::Button());
			this->buttonPreferences = (gcnew System::Windows::Forms::Button());
			this->ttHelp = (gcnew System::Windows::Forms::ToolTip(this->components));
			this->btnAbout = (gcnew System::Windows::Forms::Button());
			this->checkBoxNoPadding = (gcnew System::Windows::Forms::CheckBox());
			this->textBoxMT = (gcnew System::Windows::Forms::TextBox());
			this->textBoxPrefixUser = (gcnew System::Windows::Forms::TextBox());
			this->checkBoxOptionP = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxAddPrefix = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxOptionE = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxOptionMT = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxOptionR = (gcnew System::Windows::Forms::CheckBox());
			this->textBoxR = (gcnew System::Windows::Forms::TextBox());
			this->trackBarR = (gcnew System::Windows::Forms::TrackBar());
			this->chkIgnoreChunkSize = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxExactRice = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxRiceParameterSearch = (gcnew System::Windows::Forms::CheckBox());
			this->buttonClearCommandLine = (gcnew System::Windows::Forms::Button());
			this->groupBoxAdditionalOptions = (gcnew System::Windows::Forms::GroupBox());
			this->grpbCuesheet = (gcnew System::Windows::Forms::GroupBox());
			this->checkCuesheet = (gcnew System::Windows::Forms::CheckBox());
			this->txtCuesheet = (gcnew System::Windows::Forms::TextBox());
			this->buttonClearCuesheet = (gcnew System::Windows::Forms::Button());
			this->btnCueSheet = (gcnew System::Windows::Forms::Button());
			this->grpbExtraOptions = (gcnew System::Windows::Forms::GroupBox());
			this->checkCommandLine = (gcnew System::Windows::Forms::CheckBox());
			this->comboBoxCommandLine = (gcnew System::Windows::Forms::ComboBox());
			this->btnCommandHelp = (gcnew System::Windows::Forms::Button());
			this->openCueSheet = (gcnew System::Windows::Forms::OpenFileDialog());
			this->btnViewTags = (gcnew System::Windows::Forms::Button());
			this->gbEncoding->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->tbLevel))->BeginInit();
			this->gbOutputDir->SuspendLayout();
			this->gbGeneral->SuspendLayout();
			this->gbDecoding->SuspendLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBarR))->BeginInit();
			this->groupBoxAdditionalOptions->SuspendLayout();
			this->grpbCuesheet->SuspendLayout();
			this->grpbExtraOptions->SuspendLayout();
			this->SuspendLayout();
			// 
			// lstFiles
			// 
			this->lstFiles->AllowDrop = true;
			this->lstFiles->FormattingEnabled = true;
			this->lstFiles->HorizontalScrollbar = true;
			this->lstFiles->Location = System::Drawing::Point(12, 12);
			this->lstFiles->Name = L"lstFiles";
			this->lstFiles->Size = System::Drawing::Size(393, 134);
			this->lstFiles->TabIndex = 0;
			this->lstFiles->DragDrop += gcnew System::Windows::Forms::DragEventHandler(this, &Form1::lstFiles_DragDrop);
			this->lstFiles->DragEnter += gcnew System::Windows::Forms::DragEventHandler(this, &Form1::lstFiles_DragEnter);
			// 
			// btnAdd
			// 
			this->btnAdd->Location = System::Drawing::Point(412, 12);
			this->btnAdd->Name = L"btnAdd";
			this->btnAdd->Size = System::Drawing::Size(75, 23);
			this->btnAdd->TabIndex = 1;
			this->btnAdd->Text = L"&Add files";
			this->ttHelp->SetToolTip(this->btnAdd, L"Add files to be encoded/decoded/checked etc.");
			this->btnAdd->UseVisualStyleBackColor = true;
			this->btnAdd->Click += gcnew System::EventHandler(this, &Form1::btnAdd_Click);
			// 
			// btnRemove
			// 
			this->btnRemove->Location = System::Drawing::Point(412, 41);
			this->btnRemove->Name = L"btnRemove";
			this->btnRemove->Size = System::Drawing::Size(75, 23);
			this->btnRemove->TabIndex = 2;
			this->btnRemove->Text = L"&Remove file";
			this->ttHelp->SetToolTip(this->btnRemove, L"Remove one file from the list");
			this->btnRemove->UseVisualStyleBackColor = true;
			this->btnRemove->Click += gcnew System::EventHandler(this, &Form1::btnRemove_Click);
			// 
			// btnClear
			// 
			this->btnClear->Location = System::Drawing::Point(412, 124);
			this->btnClear->Name = L"btnClear";
			this->btnClear->Size = System::Drawing::Size(75, 23);
			this->btnClear->TabIndex = 4;
			this->btnClear->Text = L"&Clear filelist";
			this->ttHelp->SetToolTip(this->btnClear, L"Clear the list of files to be encoded/decoded/checked etc.");
			this->btnClear->UseVisualStyleBackColor = true;
			this->btnClear->Click += gcnew System::EventHandler(this, &Form1::btnClear_Click);
			// 
			// dlgAddFile
			// 
			this->dlgAddFile->Filter = L"Supported Files|*.wav;*.flac;*.ogg;*.oga;*.aif;*.aiff;*.w64;*.raw|FLAC files|*.fl"
				L"ac|Uncompressed files|*.wav;*.w64;*.aif;*.aiff;*.raw|OGG Files|*.ogg;*.oga";
			this->dlgAddFile->Multiselect = true;
			this->dlgAddFile->RestoreDirectory = true;
			this->dlgAddFile->FileOk += gcnew System::ComponentModel::CancelEventHandler(this, &Form1::dlgAddFile_FileOk);
			// 
			// gbEncoding
			// 
			this->gbEncoding->Controls->Add(this->radioButtonReplayGainAlbum_By_Tags);
			this->gbEncoding->Controls->Add(this->radioButtonReplayGainAlbum_By_Folder);
			this->gbEncoding->Controls->Add(this->radioButtonReplayGainAlbum_By_List);
			this->gbEncoding->Controls->Add(this->chkReplayGainAlbum);
			this->gbEncoding->Controls->Add(this->chkReplayGain);
			this->gbEncoding->Controls->Add(this->chkVerify);
			this->gbEncoding->Controls->Add(this->textLevel);
			this->gbEncoding->Controls->Add(this->lblLevel);
			this->gbEncoding->Controls->Add(this->tbLevel);
			this->gbEncoding->Location = System::Drawing::Point(12, 152);
			this->gbEncoding->Name = L"gbEncoding";
			this->gbEncoding->Size = System::Drawing::Size(200, 134);
			this->gbEncoding->TabIndex = 5;
			this->gbEncoding->TabStop = false;
			this->gbEncoding->Text = L"Encoding options";
			// 
			// radioButtonReplayGainAlbum_By_Tags
			// 
			this->radioButtonReplayGainAlbum_By_Tags->AutoSize = true;
			this->radioButtonReplayGainAlbum_By_Tags->Enabled = false;
			this->radioButtonReplayGainAlbum_By_Tags->Location = System::Drawing::Point(137, 110);
			this->radioButtonReplayGainAlbum_By_Tags->Name = L"radioButtonReplayGainAlbum_By_Tags";
			this->radioButtonReplayGainAlbum_By_Tags->Size = System::Drawing::Size(49, 17);
			this->radioButtonReplayGainAlbum_By_Tags->TabIndex = 8;
			this->radioButtonReplayGainAlbum_By_Tags->Text = L"Tags";
			this->ttHelp->SetToolTip(this->radioButtonReplayGainAlbum_By_Tags, resources->GetString(L"radioButtonReplayGainAlbum_By_Tags.ToolTip"));
			this->radioButtonReplayGainAlbum_By_Tags->UseVisualStyleBackColor = true;
			// 
			// radioButtonReplayGainAlbum_By_Folder
			// 
			this->radioButtonReplayGainAlbum_By_Folder->AutoSize = true;
			this->radioButtonReplayGainAlbum_By_Folder->Enabled = false;
			this->radioButtonReplayGainAlbum_By_Folder->Location = System::Drawing::Point(77, 110);
			this->radioButtonReplayGainAlbum_By_Folder->Name = L"radioButtonReplayGainAlbum_By_Folder";
			this->radioButtonReplayGainAlbum_By_Folder->Size = System::Drawing::Size(54, 17);
			this->radioButtonReplayGainAlbum_By_Folder->TabIndex = 7;
			this->radioButtonReplayGainAlbum_By_Folder->Text = L"Folder";
			this->ttHelp->SetToolTip(this->radioButtonReplayGainAlbum_By_Folder, L"Group files into albums by their parent folder.\r\n\r\nEach folder becomes one album."
				L" Simple and fast, no tags are read.\r\nUse this when your library is already organ"
				L"ised one album per folder.");
			this->radioButtonReplayGainAlbum_By_Folder->UseVisualStyleBackColor = true;
			// 
			// radioButtonReplayGainAlbum_By_List
			// 
			this->radioButtonReplayGainAlbum_By_List->AutoSize = true;
			this->radioButtonReplayGainAlbum_By_List->Checked = true;
			this->radioButtonReplayGainAlbum_By_List->Enabled = false;
			this->radioButtonReplayGainAlbum_By_List->Location = System::Drawing::Point(30, 110);
			this->radioButtonReplayGainAlbum_By_List->Name = L"radioButtonReplayGainAlbum_By_List";
			this->radioButtonReplayGainAlbum_By_List->Size = System::Drawing::Size(41, 17);
			this->radioButtonReplayGainAlbum_By_List->TabIndex = 6;
			this->radioButtonReplayGainAlbum_By_List->TabStop = true;
			this->radioButtonReplayGainAlbum_By_List->Text = L"List";
			this->ttHelp->SetToolTip(this->radioButtonReplayGainAlbum_By_List, L"Treat the entire file list as one album.\r\n\r\nAll selected files are passed to flac"
				L".exe / metaflac.exe in one call\r\nto compute a single Album Gain value for the wh"
				L"ole list.");
			this->radioButtonReplayGainAlbum_By_List->UseVisualStyleBackColor = true;
			// 
			// chkReplayGainAlbum
			// 
			this->chkReplayGainAlbum->AutoSize = true;
			this->chkReplayGainAlbum->Enabled = false;
			this->chkReplayGainAlbum->Location = System::Drawing::Point(30, 88);
			this->chkReplayGainAlbum->Name = L"chkReplayGainAlbum";
			this->chkReplayGainAlbum->Size = System::Drawing::Size(130, 17);
			this->chkReplayGainAlbum->TabIndex = 5;
			this->chkReplayGainAlbum->Text = L"Album ReplayGain by:";
			this->ttHelp->SetToolTip(this->chkReplayGainAlbum, L"Calculate Album ReplayGain");
			this->chkReplayGainAlbum->UseVisualStyleBackColor = true;
			this->chkReplayGainAlbum->CheckStateChanged += gcnew System::EventHandler(this, &Form1::chkReplayGainAlbum_CheckStateChanged);
			// 
			// chkReplayGain
			// 
			this->chkReplayGain->AutoSize = true;
			this->chkReplayGain->Location = System::Drawing::Point(13, 65);
			this->chkReplayGain->Name = L"chkReplayGain";
			this->chkReplayGain->Size = System::Drawing::Size(128, 17);
			this->chkReplayGain->TabIndex = 4;
			this->chkReplayGain->Text = L"Calculate ReplayGain";
			this->ttHelp->SetToolTip(this->chkReplayGain, L"If set, ReplayGain tags are added");
			this->chkReplayGain->UseVisualStyleBackColor = true;
			this->chkReplayGain->CheckStateChanged += gcnew System::EventHandler(this, &Form1::chkReplayGain_CheckStateChanged);
			// 
			// chkVerify
			// 
			this->chkVerify->AutoSize = true;
			this->chkVerify->Checked = true;
			this->chkVerify->CheckState = System::Windows::Forms::CheckState::Checked;
			this->chkVerify->Location = System::Drawing::Point(13, 42);
			this->chkVerify->Name = L"chkVerify";
			this->chkVerify->Size = System::Drawing::Size(123, 17);
			this->chkVerify->TabIndex = 3;
			this->chkVerify->Text = L"Verify after encoding";
			this->ttHelp->SetToolTip(this->chkVerify, L"If set, the resulting file is checked for integrity");
			this->chkVerify->UseVisualStyleBackColor = true;
			// 
			// textLevel
			// 
			this->textLevel->Cursor = System::Windows::Forms::Cursors::Arrow;
			this->textLevel->Location = System::Drawing::Point(48, 17);
			this->textLevel->Name = L"textLevel";
			this->textLevel->ReadOnly = true;
			this->textLevel->Size = System::Drawing::Size(21, 20);
			this->textLevel->TabIndex = 2;
			this->textLevel->Text = L"8";
			this->textLevel->TextAlign = System::Windows::Forms::HorizontalAlignment::Center;
			this->ttHelp->SetToolTip(this->textLevel, L"The compression level, a higher level makes smaller files, but takes longer to en"
				L"code");
			// 
			// lblLevel
			// 
			this->lblLevel->AutoSize = true;
			this->lblLevel->Location = System::Drawing::Point(10, 20);
			this->lblLevel->Name = L"lblLevel";
			this->lblLevel->Size = System::Drawing::Size(36, 13);
			this->lblLevel->TabIndex = 1;
			this->lblLevel->Text = L"Level:";
			// 
			// tbLevel
			// 
			this->tbLevel->LargeChange = 1;
			this->tbLevel->Location = System::Drawing::Point(75, 13);
			this->tbLevel->Maximum = 8;
			this->tbLevel->Name = L"tbLevel";
			this->tbLevel->Size = System::Drawing::Size(119, 45);
			this->tbLevel->TabIndex = 0;
			this->ttHelp->SetToolTip(this->tbLevel, L"Set the compression level, a higher level makes smaller files, but takes longer t"
				L"o encode");
			this->tbLevel->Value = 8;
			this->tbLevel->ValueChanged += gcnew System::EventHandler(this, &Form1::tbLevel_ValueChanged);
			// 
			// gbOutputDir
			// 
			this->gbOutputDir->Controls->Add(this->txtOutputDirectory);
			this->gbOutputDir->Controls->Add(this->btnSelectDirectory);
			this->gbOutputDir->Controls->Add(this->btnOutputDirSameAsInput);
			this->gbOutputDir->Controls->Add(this->checkBoxOverwrite);
			this->gbOutputDir->Location = System::Drawing::Point(12, 556);
			this->gbOutputDir->Name = L"gbOutputDir";
			this->gbOutputDir->Size = System::Drawing::Size(469, 71);
			this->gbOutputDir->TabIndex = 11;
			this->gbOutputDir->TabStop = false;
			this->gbOutputDir->Text = L"Output directory (only for encoding and decoding)";
			// 
			// txtOutputDirectory
			// 
			this->txtOutputDirectory->Enabled = false;
			this->txtOutputDirectory->Location = System::Drawing::Point(13, 22);
			this->txtOutputDirectory->Name = L"txtOutputDirectory";
			this->txtOutputDirectory->Size = System::Drawing::Size(327, 20);
			this->txtOutputDirectory->TabIndex = 0;
			this->txtOutputDirectory->Text = L"<< Same as input directory >>";
			// 
			// btnSelectDirectory
			// 
			this->btnSelectDirectory->Location = System::Drawing::Point(346, 21);
			this->btnSelectDirectory->Name = L"btnSelectDirectory";
			this->btnSelectDirectory->Size = System::Drawing::Size(26, 22);
			this->btnSelectDirectory->TabIndex = 1;
			this->btnSelectDirectory->Text = L"...";
			this->ttHelp->SetToolTip(this->btnSelectDirectory, L"Select an output directory");
			this->btnSelectDirectory->UseVisualStyleBackColor = true;
			this->btnSelectDirectory->Click += gcnew System::EventHandler(this, &Form1::btnSelectDirectory_Click);
			// 
			// btnOutputDirSameAsInput
			// 
			this->btnOutputDirSameAsInput->Location = System::Drawing::Point(375, 21);
			this->btnOutputDirSameAsInput->Name = L"btnOutputDirSameAsInput";
			this->btnOutputDirSameAsInput->Size = System::Drawing::Size(85, 22);
			this->btnOutputDirSameAsInput->TabIndex = 2;
			this->btnOutputDirSameAsInput->Text = L"Same as input";
			this->ttHelp->SetToolTip(this->btnOutputDirSameAsInput, L"Set output directory the same as input directory");
			this->btnOutputDirSameAsInput->UseVisualStyleBackColor = true;
			this->btnOutputDirSameAsInput->Click += gcnew System::EventHandler(this, &Form1::btnOutputDirSameAsInput_Click);
			// 
			// checkBoxOverwrite
			// 
			this->checkBoxOverwrite->AutoSize = true;
			this->checkBoxOverwrite->Location = System::Drawing::Point(13, 48);
			this->checkBoxOverwrite->Name = L"checkBoxOverwrite";
			this->checkBoxOverwrite->Size = System::Drawing::Size(163, 17);
			this->checkBoxOverwrite->TabIndex = 3;
			this->checkBoxOverwrite->Text = L"Overwrite existing output files";
			this->ttHelp->SetToolTip(this->checkBoxOverwrite, L"-f, --force\r\nForce overwriting of output files.\r\nWarning! No confirmation!");
			this->checkBoxOverwrite->UseVisualStyleBackColor = true;
			this->checkBoxOverwrite->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxOverwrite_CheckedChanged);
			// 
			// btnEncode
			// 
			this->btnEncode->Location = System::Drawing::Point(12, 633);
			this->btnEncode->Name = L"btnEncode";
			this->btnEncode->Size = System::Drawing::Size(75, 23);
			this->btnEncode->TabIndex = 16;
			this->btnEncode->Text = L"&Encode";
			this->ttHelp->SetToolTip(this->btnEncode, L"Encode WAV files or re-encode FLAC files to FLAC");
			this->btnEncode->UseVisualStyleBackColor = true;
			this->btnEncode->Click += gcnew System::EventHandler(this, &Form1::btnEncode_Click);
			// 
			// btnDecode
			// 
			this->btnDecode->Location = System::Drawing::Point(107, 633);
			this->btnDecode->Name = L"btnDecode";
			this->btnDecode->Size = System::Drawing::Size(75, 23);
			this->btnDecode->TabIndex = 17;
			this->btnDecode->Text = L"&Decode";
			this->ttHelp->SetToolTip(this->btnDecode, L"Decode FLAC-files to WAV-files");
			this->btnDecode->UseVisualStyleBackColor = true;
			this->btnDecode->Click += gcnew System::EventHandler(this, &Form1::btnDecode_Click);
			// 
			// btnTest
			// 
			this->btnTest->Location = System::Drawing::Point(201, 633);
			this->btnTest->Name = L"btnTest";
			this->btnTest->Size = System::Drawing::Size(90, 23);
			this->btnTest->TabIndex = 18;
			this->btnTest->Text = L"&Test for errors";
			this->ttHelp->SetToolTip(this->btnTest, L"Test whether FLAC-file is not corrupt");
			this->btnTest->UseVisualStyleBackColor = true;
			this->btnTest->Click += gcnew System::EventHandler(this, &Form1::btnTest_Click);
			// 
			// btnFingerprint
			// 
			this->btnFingerprint->Location = System::Drawing::Point(311, 633);
			this->btnFingerprint->Name = L"btnFingerprint";
			this->btnFingerprint->Size = System::Drawing::Size(75, 23);
			this->btnFingerprint->TabIndex = 19;
			this->btnFingerprint->Text = L"&Fingerprint";
			this->ttHelp->SetToolTip(this->btnFingerprint, L"Show MD5 sums of FLAC-files");
			this->btnFingerprint->UseVisualStyleBackColor = true;
			this->btnFingerprint->Click += gcnew System::EventHandler(this, &Form1::btnFingerprint_Click);
			// 
			// btnExit
			// 
			this->btnExit->Location = System::Drawing::Point(406, 633);
			this->btnExit->Name = L"btnExit";
			this->btnExit->Size = System::Drawing::Size(75, 23);
			this->btnExit->TabIndex = 20;
			this->btnExit->Text = L"E&xit";
			this->ttHelp->SetToolTip(this->btnExit, L"Exit FLAC Frontend-H");
			this->btnExit->UseVisualStyleBackColor = true;
			this->btnExit->Click += gcnew System::EventHandler(this, &Form1::btnExit_Click);
			// 
			// gbGeneral
			// 
			this->gbGeneral->Controls->Add(this->chkKeepForeign);
			this->gbGeneral->Controls->Add(this->chkOggFlac);
			this->gbGeneral->Controls->Add(this->chkDeleteInput);
			this->gbGeneral->Location = System::Drawing::Point(220, 152);
			this->gbGeneral->Name = L"gbGeneral";
			this->gbGeneral->Size = System::Drawing::Size(185, 88);
			this->gbGeneral->TabIndex = 6;
			this->gbGeneral->TabStop = false;
			this->gbGeneral->Text = L"General options";
			// 
			// chkKeepForeign
			// 
			this->chkKeepForeign->AutoSize = true;
			this->chkKeepForeign->Location = System::Drawing::Point(13, 65);
			this->chkKeepForeign->Name = L"chkKeepForeign";
			this->chkKeepForeign->Size = System::Drawing::Size(133, 17);
			this->chkKeepForeign->TabIndex = 2;
			this->chkKeepForeign->Text = L"Keep foreign metadata";
			this->ttHelp->SetToolTip(this->chkKeepForeign, L"Keep foreign metadata (like BWF-chunks), see the flac website for more informatio"
				L"n");
			this->chkKeepForeign->UseVisualStyleBackColor = true;
			// 
			// chkOggFlac
			// 
			this->chkOggFlac->AutoSize = true;
			this->chkOggFlac->Location = System::Drawing::Point(13, 42);
			this->chkOggFlac->Name = L"chkOggFlac";
			this->chkOggFlac->Size = System::Drawing::Size(153, 17);
			this->chkOggFlac->TabIndex = 1;
			this->chkOggFlac->Text = L"Create/read as OGG-FLAC";
			this->ttHelp->SetToolTip(this->chkOggFlac, L"Create a FLAC-file in the OGG container or force the input file to be read as OGG"
				L"");
			this->chkOggFlac->UseVisualStyleBackColor = true;
			// 
			// chkDeleteInput
			// 
			this->chkDeleteInput->AutoSize = true;
			this->chkDeleteInput->Location = System::Drawing::Point(13, 19);
			this->chkDeleteInput->Name = L"chkDeleteInput";
			this->chkDeleteInput->Size = System::Drawing::Size(104, 17);
			this->chkDeleteInput->TabIndex = 0;
			this->chkDeleteInput->Text = L"Delete input files";
			this->ttHelp->SetToolTip(this->chkDeleteInput, L"Delete the input files after a successful encode or decode operation");
			this->chkDeleteInput->UseVisualStyleBackColor = true;
			// 
			// gbDecoding
			// 
			this->gbDecoding->Controls->Add(this->chkDecodeThroughErrors);
			this->gbDecoding->Location = System::Drawing::Point(220, 244);
			this->gbDecoding->Name = L"gbDecoding";
			this->gbDecoding->Size = System::Drawing::Size(185, 42);
			this->gbDecoding->TabIndex = 7;
			this->gbDecoding->TabStop = false;
			this->gbDecoding->Text = L"Decoding/testing options";
			// 
			// chkDecodeThroughErrors
			// 
			this->chkDecodeThroughErrors->AutoSize = true;
			this->chkDecodeThroughErrors->Location = System::Drawing::Point(13, 19);
			this->chkDecodeThroughErrors->Name = L"chkDecodeThroughErrors";
			this->chkDecodeThroughErrors->Size = System::Drawing::Size(154, 17);
			this->chkDecodeThroughErrors->TabIndex = 0;
			this->chkDecodeThroughErrors->Text = L"Decode/test through errors";
			this->ttHelp->SetToolTip(this->chkDecodeThroughErrors, L"When errors are found during decoding, do not stop");
			this->chkDecodeThroughErrors->UseVisualStyleBackColor = true;
			// 
			// btnHelp
			// 
			this->btnHelp->Location = System::Drawing::Point(412, 234);
			this->btnHelp->Name = L"btnHelp";
			this->btnHelp->Size = System::Drawing::Size(75, 23);
			this->btnHelp->TabIndex = 14;
			this->btnHelp->Text = L"&Help";
			this->ttHelp->SetToolTip(this->btnHelp, L"Place your mouse pointer over an option to get more information");
			this->btnHelp->UseVisualStyleBackColor = true;
			this->btnHelp->Click += gcnew System::EventHandler(this, &Form1::btnHelp_Click);
			// 
			// btnAdvanced
			// 
			this->btnAdvanced->Enabled = false;
			this->btnAdvanced->Location = System::Drawing::Point(412, 167);
			this->btnAdvanced->Name = L"btnAdvanced";
			this->btnAdvanced->Size = System::Drawing::Size(75, 23);
			this->btnAdvanced->TabIndex = 12;
			this->btnAdvanced->Text = L"Ad&vanced";
			this->ttHelp->SetToolTip(this->btnAdvanced, L"See advanced options");
			this->btnAdvanced->UseVisualStyleBackColor = true;
			this->btnAdvanced->Visible = false;
			this->btnAdvanced->Click += gcnew System::EventHandler(this, &Form1::btnAdvanced_Click);
			// 
			// buttonPreferences
			// 
			this->buttonPreferences->Location = System::Drawing::Point(412, 205);
			this->buttonPreferences->Name = L"buttonPreferences";
			this->buttonPreferences->Size = System::Drawing::Size(75, 23);
			this->buttonPreferences->TabIndex = 13;
			this->buttonPreferences->Text = L"&Preferences";
			this->ttHelp->SetToolTip(this->buttonPreferences, L"App\'s preferences");
			this->buttonPreferences->UseVisualStyleBackColor = true;
			this->buttonPreferences->Click += gcnew System::EventHandler(this, &Form1::buttonPreferences_Click);
			// 
			// btnAbout
			// 
			this->btnAbout->Location = System::Drawing::Point(412, 263);
			this->btnAbout->Name = L"btnAbout";
			this->btnAbout->Size = System::Drawing::Size(75, 23);
			this->btnAbout->TabIndex = 15;
			this->btnAbout->Text = L"A&bout";
			this->ttHelp->SetToolTip(this->btnAbout, L"Get version number of FLAC Frontend-H");
			this->btnAbout->UseVisualStyleBackColor = true;
			this->btnAbout->Click += gcnew System::EventHandler(this, &Form1::btnAbout_Click);
			// 
			// checkBoxNoPadding
			// 
			this->checkBoxNoPadding->AutoSize = true;
			this->checkBoxNoPadding->Location = System::Drawing::Point(221, 42);
			this->checkBoxNoPadding->Name = L"checkBoxNoPadding";
			this->checkBoxNoPadding->Size = System::Drawing::Size(108, 17);
			this->checkBoxNoPadding->TabIndex = 10;
			this->checkBoxNoPadding->Text = L"Remove Padding";
			this->ttHelp->SetToolTip(this->checkBoxNoPadding, L"--no-padding");
			this->checkBoxNoPadding->UseVisualStyleBackColor = true;
			this->checkBoxNoPadding->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxNoPadding_CheckedChanged);
			// 
			// textBoxMT
			// 
			this->textBoxMT->Enabled = false;
			this->textBoxMT->Location = System::Drawing::Point(153, 63);
			this->textBoxMT->Name = L"textBoxMT";
			this->textBoxMT->Size = System::Drawing::Size(25, 20);
			this->textBoxMT->TabIndex = 3;
			this->textBoxMT->Text = L"1";
			this->textBoxMT->TextAlign = System::Windows::Forms::HorizontalAlignment::Center;
			this->ttHelp->SetToolTip(this->textBoxMT, L"-j##, --threads=##\r\nUse ## threads for encoding.\r\nNote!\r\nOnly compatible with FLA"
				L"C version 1.5.0 or higher.");
			this->textBoxMT->TextChanged += gcnew System::EventHandler(this, &Form1::textBoxMT_TextChanged);
			this->textBoxMT->KeyPress += gcnew System::Windows::Forms::KeyPressEventHandler(this, &Form1::textBoxMT_KeyPress);
			this->textBoxMT->Validating += gcnew System::ComponentModel::CancelEventHandler(this, &Form1::textBoxMT_Validating);
			// 
			// textBoxPrefixUser
			// 
			this->textBoxPrefixUser->Enabled = false;
			this->textBoxPrefixUser->Location = System::Drawing::Point(185, 109);
			this->textBoxPrefixUser->Name = L"textBoxPrefixUser";
			this->textBoxPrefixUser->Size = System::Drawing::Size(275, 20);
			this->textBoxPrefixUser->TabIndex = 6;
			this->ttHelp->SetToolTip(this->textBoxPrefixUser, resources->GetString(L"textBoxPrefixUser.ToolTip"));
			this->textBoxPrefixUser->TextChanged += gcnew System::EventHandler(this, &Form1::textBoxPrefixUser_TextChanged);
			// 
			// checkBoxOptionP
			// 
			this->checkBoxOptionP->AutoSize = true;
			this->checkBoxOptionP->Location = System::Drawing::Point(13, 19);
			this->checkBoxOptionP->Name = L"checkBoxOptionP";
			this->checkBoxOptionP->Size = System::Drawing::Size(79, 17);
			this->checkBoxOptionP->TabIndex = 0;
			this->checkBoxOptionP->Text = L"Option \"-p\"";
			this->ttHelp->SetToolTip(this->checkBoxOptionP, L"-p, --qlp-coeff-precision-search\r\n\r\nDo exhaustive search of LP coefficient quanti"
				L"zation (expensive!);\r\noverrides -q;\r\ndoes nothing if using -l 0");
			this->checkBoxOptionP->UseVisualStyleBackColor = true;
			this->checkBoxOptionP->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxOptionP_CheckedChanged);
			// 
			// checkBoxAddPrefix
			// 
			this->checkBoxAddPrefix->AutoSize = true;
			this->checkBoxAddPrefix->Location = System::Drawing::Point(13, 111);
			this->checkBoxAddPrefix->Name = L"checkBoxAddPrefix";
			this->checkBoxAddPrefix->Size = System::Drawing::Size(172, 17);
			this->checkBoxAddPrefix->TabIndex = 5;
			this->checkBoxAddPrefix->Text = L"Add a prefix to output filename:";
			this->ttHelp->SetToolTip(this->checkBoxAddPrefix, resources->GetString(L"checkBoxAddPrefix.ToolTip"));
			this->checkBoxAddPrefix->UseVisualStyleBackColor = true;
			this->checkBoxAddPrefix->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxAddPrefix_CheckedChanged);
			// 
			// checkBoxOptionE
			// 
			this->checkBoxOptionE->AutoSize = true;
			this->checkBoxOptionE->Location = System::Drawing::Point(13, 42);
			this->checkBoxOptionE->Name = L"checkBoxOptionE";
			this->checkBoxOptionE->Size = System::Drawing::Size(79, 17);
			this->checkBoxOptionE->TabIndex = 1;
			this->checkBoxOptionE->Text = L"Option \"-e\"";
			this->ttHelp->SetToolTip(this->checkBoxOptionE, L"-e, --exhaustive-model-search\r\n\r\nDo exhaustive model search (expensive!)");
			this->checkBoxOptionE->UseVisualStyleBackColor = true;
			this->checkBoxOptionE->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxOptionE_CheckedChanged);
			// 
			// checkBoxOptionMT
			// 
			this->checkBoxOptionMT->AutoSize = true;
			this->checkBoxOptionMT->Location = System::Drawing::Point(13, 65);
			this->checkBoxOptionMT->Name = L"checkBoxOptionMT";
			this->checkBoxOptionMT->Size = System::Drawing::Size(140, 17);
			this->checkBoxOptionMT->TabIndex = 2;
			this->checkBoxOptionMT->Text = L"Multithreading. Threads:";
			this->ttHelp->SetToolTip(this->checkBoxOptionMT, L"-j##, --threads=##\r\n\r\nUse ## threads for encoding.\r\nNote!\r\nOnly compatible with F"
				L"LAC version 1.5.0 or higher.");
			this->checkBoxOptionMT->UseVisualStyleBackColor = true;
			this->checkBoxOptionMT->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxOptionMT_CheckedChanged);
			// 
			// checkBoxOptionR
			// 
			this->checkBoxOptionR->AutoSize = true;
			this->checkBoxOptionR->Location = System::Drawing::Point(221, 19);
			this->checkBoxOptionR->Name = L"checkBoxOptionR";
			this->checkBoxOptionR->Size = System::Drawing::Size(79, 17);
			this->checkBoxOptionR->TabIndex = 7;
			this->checkBoxOptionR->Text = L"Option \"-r\":";
			this->ttHelp->SetToolTip(this->checkBoxOptionR, resources->GetString(L"checkBoxOptionR.ToolTip"));
			this->checkBoxOptionR->UseVisualStyleBackColor = true;
			this->checkBoxOptionR->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxOptionR_CheckedChanged);
			// 
			// textBoxR
			// 
			this->textBoxR->Cursor = System::Windows::Forms::Cursors::Arrow;
			this->textBoxR->Enabled = false;
			this->textBoxR->Location = System::Drawing::Point(300, 17);
			this->textBoxR->Name = L"textBoxR";
			this->textBoxR->ReadOnly = true;
			this->textBoxR->Size = System::Drawing::Size(21, 20);
			this->textBoxR->TabIndex = 8;
			this->textBoxR->Text = L"8";
			this->textBoxR->TextAlign = System::Windows::Forms::HorizontalAlignment::Center;
			this->ttHelp->SetToolTip(this->textBoxR, resources->GetString(L"textBoxR.ToolTip"));
			// 
			// trackBarR
			// 
			this->trackBarR->Enabled = false;
			this->trackBarR->LargeChange = 1;
			this->trackBarR->Location = System::Drawing::Point(327, 13);
			this->trackBarR->Maximum = 8;
			this->trackBarR->Name = L"trackBarR";
			this->trackBarR->Size = System::Drawing::Size(119, 45);
			this->trackBarR->TabIndex = 9;
			this->ttHelp->SetToolTip(this->trackBarR, resources->GetString(L"trackBarR.ToolTip"));
			this->trackBarR->Value = 8;
			this->trackBarR->ValueChanged += gcnew System::EventHandler(this, &Form1::trackBarR_ValueChanged);
			// 
			// chkIgnoreChunkSize
			// 
			this->chkIgnoreChunkSize->AutoSize = true;
			this->chkIgnoreChunkSize->Location = System::Drawing::Point(13, 88);
			this->chkIgnoreChunkSize->Name = L"chkIgnoreChunkSize";
			this->chkIgnoreChunkSize->Size = System::Drawing::Size(125, 17);
			this->chkIgnoreChunkSize->TabIndex = 4;
			this->chkIgnoreChunkSize->Text = L"Ignore WAVE filesize";
			this->ttHelp->SetToolTip(this->chkIgnoreChunkSize, L"For files > 4GB, use with caution!");
			this->chkIgnoreChunkSize->UseVisualStyleBackColor = true;
			// 
			// checkBoxExactRice
			// 
			this->checkBoxExactRice->AutoSize = true;
			this->checkBoxExactRice->Enabled = false;
			this->checkBoxExactRice->Location = System::Drawing::Point(221, 65);
			this->checkBoxExactRice->Name = L"checkBoxExactRice";
			this->checkBoxExactRice->Size = System::Drawing::Size(78, 17);
			this->checkBoxExactRice->TabIndex = 11;
			this->checkBoxExactRice->Text = L"Exact Rice";
			this->ttHelp->SetToolTip(this->checkBoxExactRice, L"--exact-rice\r\n\r\nExact Rice codeword length calculation.");
			this->checkBoxExactRice->UseVisualStyleBackColor = true;
			this->checkBoxExactRice->Visible = false;
			this->checkBoxExactRice->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxExactRice_CheckedChanged);
			// 
			// checkBoxRiceParameterSearch
			// 
			this->checkBoxRiceParameterSearch->AutoSize = true;
			this->checkBoxRiceParameterSearch->Enabled = false;
			this->checkBoxRiceParameterSearch->Location = System::Drawing::Point(221, 88);
			this->checkBoxRiceParameterSearch->Name = L"checkBoxRiceParameterSearch";
			this->checkBoxRiceParameterSearch->Size = System::Drawing::Size(133, 17);
			this->checkBoxRiceParameterSearch->TabIndex = 12;
			this->checkBoxRiceParameterSearch->Text = L"Rice parameter search";
			this->ttHelp->SetToolTip(this->checkBoxRiceParameterSearch, L"--rice-parameter-search");
			this->checkBoxRiceParameterSearch->UseVisualStyleBackColor = true;
			this->checkBoxRiceParameterSearch->Visible = false;
			this->checkBoxRiceParameterSearch->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkBoxRiceParameterSearch_CheckedChanged);
			// 
			// buttonClearCommandLine
			// 
			this->buttonClearCommandLine->Enabled = false;
			this->buttonClearCommandLine->Location = System::Drawing::Point(346, 19);
			this->buttonClearCommandLine->Name = L"buttonClearCommandLine";
			this->buttonClearCommandLine->Size = System::Drawing::Size(48, 22);
			this->buttonClearCommandLine->TabIndex = 2;
			this->buttonClearCommandLine->Text = L"Clear";
			this->ttHelp->SetToolTip(this->buttonClearCommandLine, L"\'Click\" clears current line.\r\n\r\n\'Shift+Click\' clears the whole history.");
			this->buttonClearCommandLine->UseVisualStyleBackColor = true;
			this->buttonClearCommandLine->Click += gcnew System::EventHandler(this, &Form1::buttonClearCommandLine_Click);
			// 
			// groupBoxAdditionalOptions
			// 
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxOptionP);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxOptionE);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxOptionMT);
			this->groupBoxAdditionalOptions->Controls->Add(this->textBoxMT);
			this->groupBoxAdditionalOptions->Controls->Add(this->chkIgnoreChunkSize);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxAddPrefix);
			this->groupBoxAdditionalOptions->Controls->Add(this->textBoxPrefixUser);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxOptionR);
			this->groupBoxAdditionalOptions->Controls->Add(this->textBoxR);
			this->groupBoxAdditionalOptions->Controls->Add(this->trackBarR);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxNoPadding);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxExactRice);
			this->groupBoxAdditionalOptions->Controls->Add(this->checkBoxRiceParameterSearch);
			this->groupBoxAdditionalOptions->Location = System::Drawing::Point(12, 292);
			this->groupBoxAdditionalOptions->Name = L"groupBoxAdditionalOptions";
			this->groupBoxAdditionalOptions->Size = System::Drawing::Size(469, 138);
			this->groupBoxAdditionalOptions->TabIndex = 8;
			this->groupBoxAdditionalOptions->TabStop = false;
			this->groupBoxAdditionalOptions->Text = L"Additional options";
			// 
			// grpbCuesheet
			// 
			this->grpbCuesheet->Controls->Add(this->checkCuesheet);
			this->grpbCuesheet->Controls->Add(this->txtCuesheet);
			this->grpbCuesheet->Controls->Add(this->buttonClearCuesheet);
			this->grpbCuesheet->Controls->Add(this->btnCueSheet);
			this->grpbCuesheet->Location = System::Drawing::Point(12, 496);
			this->grpbCuesheet->Name = L"grpbCuesheet";
			this->grpbCuesheet->Size = System::Drawing::Size(469, 54);
			this->grpbCuesheet->TabIndex = 10;
			this->grpbCuesheet->TabStop = false;
			this->grpbCuesheet->Text = L"Embed cuesheet (only for encoding)";
			// 
			// checkCuesheet
			// 
			this->checkCuesheet->AutoSize = true;
			this->checkCuesheet->Location = System::Drawing::Point(13, 22);
			this->checkCuesheet->Name = L"checkCuesheet";
			this->checkCuesheet->Size = System::Drawing::Size(59, 17);
			this->checkCuesheet->TabIndex = 0;
			this->checkCuesheet->Text = L"Enable";
			this->checkCuesheet->UseVisualStyleBackColor = true;
			this->checkCuesheet->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkCuesheet_CheckedChanged);
			// 
			// txtCuesheet
			// 
			this->txtCuesheet->Enabled = false;
			this->txtCuesheet->Location = System::Drawing::Point(78, 20);
			this->txtCuesheet->Name = L"txtCuesheet";
			this->txtCuesheet->Size = System::Drawing::Size(262, 20);
			this->txtCuesheet->TabIndex = 1;
			// 
			// buttonClearCuesheet
			// 
			this->buttonClearCuesheet->Enabled = false;
			this->buttonClearCuesheet->Location = System::Drawing::Point(346, 19);
			this->buttonClearCuesheet->Name = L"buttonClearCuesheet";
			this->buttonClearCuesheet->Size = System::Drawing::Size(48, 22);
			this->buttonClearCuesheet->TabIndex = 2;
			this->buttonClearCuesheet->Text = L"Clear";
			this->buttonClearCuesheet->UseVisualStyleBackColor = true;
			this->buttonClearCuesheet->Click += gcnew System::EventHandler(this, &Form1::buttonClearCuesheet_Click);
			// 
			// btnCueSheet
			// 
			this->btnCueSheet->Enabled = false;
			this->btnCueSheet->Location = System::Drawing::Point(400, 19);
			this->btnCueSheet->Name = L"btnCueSheet";
			this->btnCueSheet->Size = System::Drawing::Size(60, 22);
			this->btnCueSheet->TabIndex = 3;
			this->btnCueSheet->Text = L"Select";
			this->btnCueSheet->UseVisualStyleBackColor = true;
			this->btnCueSheet->Click += gcnew System::EventHandler(this, &Form1::btnCueSheet_Click);
			// 
			// grpbExtraOptions
			// 
			this->grpbExtraOptions->Controls->Add(this->checkCommandLine);
			this->grpbExtraOptions->Controls->Add(this->comboBoxCommandLine);
			this->grpbExtraOptions->Controls->Add(this->buttonClearCommandLine);
			this->grpbExtraOptions->Controls->Add(this->btnCommandHelp);
			this->grpbExtraOptions->Location = System::Drawing::Point(12, 436);
			this->grpbExtraOptions->Name = L"grpbExtraOptions";
			this->grpbExtraOptions->Size = System::Drawing::Size(469, 54);
			this->grpbExtraOptions->TabIndex = 9;
			this->grpbExtraOptions->TabStop = false;
			this->grpbExtraOptions->Text = L"Extra command line options";
			// 
			// checkCommandLine
			// 
			this->checkCommandLine->AutoSize = true;
			this->checkCommandLine->Location = System::Drawing::Point(13, 22);
			this->checkCommandLine->Name = L"checkCommandLine";
			this->checkCommandLine->Size = System::Drawing::Size(59, 17);
			this->checkCommandLine->TabIndex = 0;
			this->checkCommandLine->Text = L"Enable";
			this->checkCommandLine->UseVisualStyleBackColor = true;
			this->checkCommandLine->CheckedChanged += gcnew System::EventHandler(this, &Form1::checkCommandLine_CheckedChanged);
			// 
			// comboBoxCommandLine
			// 
			this->comboBoxCommandLine->AutoCompleteMode = System::Windows::Forms::AutoCompleteMode::Suggest;
			this->comboBoxCommandLine->AutoCompleteSource = System::Windows::Forms::AutoCompleteSource::ListItems;
			this->comboBoxCommandLine->Enabled = false;
			this->comboBoxCommandLine->FormattingEnabled = true;
			this->comboBoxCommandLine->Location = System::Drawing::Point(78, 20);
			this->comboBoxCommandLine->Name = L"comboBoxCommandLine";
			this->comboBoxCommandLine->Size = System::Drawing::Size(262, 21);
			this->comboBoxCommandLine->TabIndex = 1;
			this->comboBoxCommandLine->TextChanged += gcnew System::EventHandler(this, &Form1::comboBoxCommandLine_TextChanged);
			this->comboBoxCommandLine->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &Form1::comboBoxCommandLine_KeyDown);
			this->comboBoxCommandLine->Leave += gcnew System::EventHandler(this, &Form1::comboBoxCommandLine_Leave);
			this->comboBoxCommandLine->Validated += gcnew System::EventHandler(this, &Form1::comboBoxCommandLine_Validated);
			// 
			// btnCommandHelp
			// 
			this->btnCommandHelp->Enabled = false;
			this->btnCommandHelp->Location = System::Drawing::Point(400, 19);
			this->btnCommandHelp->Name = L"btnCommandHelp";
			this->btnCommandHelp->Size = System::Drawing::Size(60, 22);
			this->btnCommandHelp->TabIndex = 3;
			this->btnCommandHelp->Text = L"See help";
			this->btnCommandHelp->UseVisualStyleBackColor = true;
			this->btnCommandHelp->Click += gcnew System::EventHandler(this, &Form1::btnCommandHelp_Click);
			// 
			// openCueSheet
			// 
			this->openCueSheet->Filter = L"Cuesheet|*.cue";
			this->openCueSheet->RestoreDirectory = true;
			// 
			// btnViewTags
			// 
			this->btnViewTags->Location = System::Drawing::Point(412, 70);
			this->btnViewTags->Name = L"btnViewTags";
			this->btnViewTags->Size = System::Drawing::Size(75, 23);
			this->btnViewTags->TabIndex = 3;
			this->btnViewTags->Text = L"View tags";
			this->btnViewTags->UseVisualStyleBackColor = true;
			this->btnViewTags->Visible = false;
			this->btnViewTags->Click += gcnew System::EventHandler(this, &Form1::btnViewTags_Click);
			// 
			// Form1
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->AutoScroll = true;
			this->ClientSize = System::Drawing::Size(493, 666);
			this->Controls->Add(this->lstFiles);
			this->Controls->Add(this->btnAdd);
			this->Controls->Add(this->btnRemove);
			this->Controls->Add(this->btnViewTags);
			this->Controls->Add(this->btnClear);
			this->Controls->Add(this->gbEncoding);
			this->Controls->Add(this->gbGeneral);
			this->Controls->Add(this->gbDecoding);
			this->Controls->Add(this->groupBoxAdditionalOptions);
			this->Controls->Add(this->grpbExtraOptions);
			this->Controls->Add(this->grpbCuesheet);
			this->Controls->Add(this->gbOutputDir);
			this->Controls->Add(this->btnAdvanced);
			this->Controls->Add(this->buttonPreferences);
			this->Controls->Add(this->btnHelp);
			this->Controls->Add(this->btnAbout);
			this->Controls->Add(this->btnEncode);
			this->Controls->Add(this->btnDecode);
			this->Controls->Add(this->btnTest);
			this->Controls->Add(this->btnFingerprint);
			this->Controls->Add(this->btnExit);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->MaximizeBox = false;
			this->Name = L"Form1";
			this->Text = L"FLAC Frontend-H";
			this->FormClosing += gcnew System::Windows::Forms::FormClosingEventHandler(this, &Form1::Form1_FormClosing);
			this->Load += gcnew System::EventHandler(this, &Form1::Form1_Load);
			this->Shown += gcnew System::EventHandler(this, &Form1::Form1_Shown);
			this->gbEncoding->ResumeLayout(false);
			this->gbEncoding->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->tbLevel))->EndInit();
			this->gbOutputDir->ResumeLayout(false);
			this->gbOutputDir->PerformLayout();
			this->gbGeneral->ResumeLayout(false);
			this->gbGeneral->PerformLayout();
			this->gbDecoding->ResumeLayout(false);
			this->gbDecoding->PerformLayout();
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->trackBarR))->EndInit();
			this->groupBoxAdditionalOptions->ResumeLayout(false);
			this->groupBoxAdditionalOptions->PerformLayout();
			this->grpbCuesheet->ResumeLayout(false);
			this->grpbCuesheet->PerformLayout();
			this->grpbExtraOptions->ResumeLayout(false);
			this->grpbExtraOptions->PerformLayout();
			this->ResumeLayout(false);

		}
#pragma endregion

	private: void SaveSettings(String^ path) {
		StreamWriter^ writer = nullptr;
		try {
			writer = gcnew StreamWriter(path);
			writer->WriteLine("CompressionLevel: " + tbLevel->Value.ToString());
			writer->WriteLine("VerifyAfterEncoding: " + chkVerify->Checked.ToString());
			writer->WriteLine("ReplayGainEnabled: " + chkReplayGain->Checked.ToString());
			writer->WriteLine("ReplayGainAlbumEnabled: " + chkReplayGainAlbum->Checked.ToString());
			String^ replayGainAlbumByMode =
				radioButtonReplayGainAlbum_By_List->Checked ? "List" :
				radioButtonReplayGainAlbum_By_Folder->Checked ? "Folder" :
				radioButtonReplayGainAlbum_By_Tags->Checked ? "Tags" : "List";
			writer->WriteLine("ReplayGainAlbumBy: " + replayGainAlbumByMode);
			writer->WriteLine("OptionP: " + checkBoxOptionP->Checked.ToString());
			writer->WriteLine("OptionE: " + checkBoxOptionE->Checked.ToString());
			writer->WriteLine("OptionMT: " + checkBoxOptionMT->Checked.ToString());
			writer->WriteLine("MTThreads: " + textBoxMT->Text);
			writer->WriteLine("AddPrefix: " + checkBoxAddPrefix->Checked.ToString());
			writer->WriteLine("PrefixUser: " + textBoxPrefixUser->Text);
			writer->WriteLine("OptionR: " + checkBoxOptionR->Checked.ToString());
			writer->WriteLine("RLevel: " + trackBarR->Value.ToString());
			writer->WriteLine("NoPadding: " + checkBoxNoPadding->Checked.ToString());
			//writer->WriteLine("ExactRice: " + checkBoxExactRice->Checked.ToString());
			//writer->WriteLine("RiceParameterSearch: " + checkBoxRiceParameterSearch->Checked.ToString());
			if (!String::IsNullOrEmpty(lastOutputDirectory)) {
				writer->WriteLine("LastOutputDirectory: " + lastOutputDirectory);
			}
			writer->WriteLine("Overwrite: " + checkBoxOverwrite->Checked.ToString());
			writer->WriteLine("DoNotAddDuplicatesToList: " + this->PreferencesDialog->checkBoxDoNotAddDuplicatesToList->Checked.ToString());
			writer->WriteLine("CheckForUpdatesOnStartup: " + this->PreferencesDialog->checkBoxCheckForUpdatesOnStartup->Checked.ToString());
			writer->WriteLine("IgnoredVersion: " + ignoredVersion);
			writer->WriteLine("ProcessPriority: " + this->PreferencesDialog->comboBoxProcessPriority->SelectedIndex.ToString());
			writer->WriteLine("DontPreserveTimestampsPermissions: " + this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked.ToString());
			writer->WriteLine("StripReadOnlyInput: " + this->PreferencesDialog->checkBoxStripReadOnlyInput->Checked.ToString());
			writer->WriteLine("StripReadOnlyOutput: " + this->PreferencesDialog->checkBoxStripReadOnlyOutput->Checked.ToString());
			writer->WriteLine("ShowViewTagsButton: " + this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Button->Checked.ToString());
			writer->WriteLine("ShowViewTagsWindow: " + this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Window->Checked.ToString());
			writer->WriteLine("ParallelTagsReading: " + this->PreferencesDialog->checkBoxPreferences_Parallel_Tags_Reading->Checked.ToString());
			writer->WriteLine("EnableCommandLine: " + checkCommandLine->Checked.ToString());
			writer->WriteLine("SaveCommandLineHistory: " + this->PreferencesDialog->checkBoxSaveCommandLineHistory->Checked.ToString());
			writer->WriteLine("CommandLineHistoryLimit: " + this->PreferencesDialog->numericUpDownCommandLineHistoryLimit->Value.ToString());
			writer->WriteLine("CommandLineOptions: " + comboBoxCommandLine->Text);

			if (PreferencesDialog->checkBoxSaveCommandLineHistory->Checked) {
				for each (String ^ cmd in comboBoxCommandLine->Items) {
					writer->WriteLine("CommandLineHistory: " + cmd);
				}
			}
		}
		catch (Exception^ ex) {
			MessageBox::Show(
				"Failed to save settings file:\n" + ex->Message,
				"Error",
				MessageBoxButtons::OK,
				MessageBoxIcon::Error
			);
		}
		finally {
			if (writer != nullptr) {
				delete writer;
			}
		}
	}
	private: void LoadSettings(String^ path) {
		if (!File::Exists(path)) return;

		try {
			StreamReader^ reader = gcnew StreamReader(path);
			try {
				while (!reader->EndOfStream) {
					String^ line = reader->ReadLine();
					// Split only on the first colon so paths like "C:\Music" are not broken.
					int colonIdx = line->IndexOf(':');
					if (colonIdx <= 0) continue;
					String^ key = line->Substring(0, colonIdx)->Trim();
					String^ value = line->Substring(colonIdx + 1)->Trim();

					if (key == "CompressionLevel") {
						int v = 0;
						if (Int32::TryParse(value, v)) {
							// Clamp to TrackBar range
							if (v < tbLevel->Minimum) v = tbLevel->Minimum;
							if (v > tbLevel->Maximum) v = tbLevel->Maximum;
							tbLevel->Value = v;
						}
					}
					else if (key == "VerifyAfterEncoding") {
						bool b = false;
						if (Boolean::TryParse(value, b)) chkVerify->Checked = b;
					}
					else if (key == "ReplayGainEnabled") {
						bool b = false;
						if (Boolean::TryParse(value, b)) chkReplayGain->Checked = b;
					}
					else if (key == "ReplayGainAlbumEnabled") {
						bool b = false;
						if (Boolean::TryParse(value, b)) chkReplayGainAlbum->Checked = b;
					}
					else if (key == "ReplayGainAlbumBy") {
						if (value == "List") radioButtonReplayGainAlbum_By_List->Checked = true;
						else if (value == "Folder") radioButtonReplayGainAlbum_By_Folder->Checked = true;
						else if (value == "Tags") radioButtonReplayGainAlbum_By_Tags->Checked = true;
					}
					else if (key == "OptionP") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxOptionP->Checked = b;
					}
					else if (key == "OptionE") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxOptionE->Checked = b;
					}
					else if (key == "OptionMT") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxOptionMT->Checked = b;
					}
					else if (key == "MTThreads") {
						// Only accept non-negative integers; otherwise keep default "1".
						int v = 0;
						if (Int32::TryParse(value, v) && v >= 0) {
							textBoxMT->Text = v.ToString();
						}
					}
					else if (key == "AddPrefix") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxAddPrefix->Checked = b;
					}
					else if (key == "PrefixUser") {
						textBoxPrefixUser->Text = value;
					}
					else if (key == "OptionR") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxOptionR->Checked = b;
					}
					else if (key == "RLevel") {
						int v = 0;
						if (Int32::TryParse(value, v)) {
							// Clamp to TrackBar range
							if (v < trackBarR->Minimum) v = trackBarR->Minimum;
							if (v > trackBarR->Maximum) v = trackBarR->Maximum;
							trackBarR->Value = v;
						}
					}
					else if (key == "NoPadding") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxNoPadding->Checked = b;
					}
					//else if (key == "ExactRice") {
					//    bool b = false;
					//    if (Boolean::TryParse(value, b)) checkBoxExactRice->Checked = b;
					//}
					//else if (key == "RiceParameterSearch") {
					//    bool b = false;
					//    if (Boolean::TryParse(value, b)) checkBoxRiceParameterSearch->Checked = b;
					//}
					else if (key == "LastOutputDirectory") {
						// Restore the last output directory for the folder browser dialog.
						if (!String::IsNullOrEmpty(value) && Directory::Exists(value)) {
							lastOutputDirectory = value;
						}
					}
					else if (key == "Overwrite") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkBoxOverwrite->Checked = b;
					}
					else if (key == "DoNotAddDuplicatesToList") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxDoNotAddDuplicatesToList->Checked = b;
					}
					else if (key == "CheckForUpdatesOnStartup") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxCheckForUpdatesOnStartup->Checked = b;
					}
					else if (key == "IgnoredVersion") {
						ignoredVersion = value;
					}
					else if (key == "ProcessPriority") {
						int idx = 0;
						if (Int32::TryParse(value, idx)) {
							if (idx >= 0 && idx < this->PreferencesDialog->comboBoxProcessPriority->Items->Count) {
								this->PreferencesDialog->comboBoxProcessPriority->SelectedIndex = idx;
							}
						}
					}
					else if (key == "DontPreserveTimestampsPermissions") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked = b;
					}
					else if (key == "StripReadOnlyInput") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxStripReadOnlyInput->Checked = b;
					}
					else if (key == "StripReadOnlyOutput") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxStripReadOnlyOutput->Checked = b;
					}
					else if (key == "ShowViewTagsButton") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Button->Checked = b;
					}
					else if (key == "ShowViewTagsWindow") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Window->Checked = b;
					}
					else if (key == "ParallelTagsReading") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxPreferences_Parallel_Tags_Reading->Checked = b;
					}
					else if (key == "EnableCommandLine") {
						bool b = false;
						if (Boolean::TryParse(value, b)) checkCommandLine->Checked = b;
					}
					else if (key == "SaveCommandLineHistory") {
						bool b = false;
						if (Boolean::TryParse(value, b)) this->PreferencesDialog->checkBoxSaveCommandLineHistory->Checked = b;
					}
					else if (key == "CommandLineHistoryLimit") {
						Decimal v = 0;
						if (Decimal::TryParse(value, v)) {
							NumericUpDown^ nud = this->PreferencesDialog->numericUpDownCommandLineHistoryLimit;
							if (v < nud->Minimum) v = nud->Minimum;
							if (v > nud->Maximum) v = nud->Maximum;
							nud->Value = v;
						}
					}
					else if (key == "CommandLineOptions") {
						comboBoxCommandLine->Text = value;
					}
					else if (key == "CommandLineHistory" && PreferencesDialog->checkBoxSaveCommandLineHistory->Checked) {
						comboBoxCommandLine->Items->Add(value);
					}
				}
			}
			finally {
				reader->Close();
			}
		}
		catch (Exception^) {
			// settings.txt could not be read (locked, deleted, corrupted, etc.).
			// Silently fall back to defaults; the app must still start.
		}
	}
	private: System::Diagnostics::ProcessPriorityClass GetSelectedPriority() {
		switch (this->PreferencesDialog->comboBoxProcessPriority->SelectedIndex) {
		case 0: return System::Diagnostics::ProcessPriorityClass::Idle;
		case 1: return System::Diagnostics::ProcessPriorityClass::BelowNormal;
		case 2: return System::Diagnostics::ProcessPriorityClass::Normal;
		case 3: return System::Diagnostics::ProcessPriorityClass::AboveNormal;
		case 4: return System::Diagnostics::ProcessPriorityClass::High;
		default: return System::Diagnostics::ProcessPriorityClass::Normal;
		}
	}
	private: void CheckForUpdate(bool manual) {
		// Guard against overlapping checks: with the async pattern the
		// window between the call and the completion callback now spans
		// seconds of network latency, so two triggers (Form1_Shown and
		// the preferences checkbox) can overlap.
		if (isCheckingForUpdate) {
			return;
		}
		isCheckingForUpdate = true;
		isManualUpdateCheck = manual;
		try {
			// Enable modern TLS protocols for secure connection.
			// Must be set BEFORE the request starts: .NET Framework 4.0 does not
			// enable TLS 1.2 by default.
			//
			// On .NET 4.0 the SecurityProtocol setter REJECTS the Tls11/Tls12
			// bits with NotSupportedException, and Windows XP Schannel cannot
			// do TLS 1.2 anyway. Try the full set first; on failure fall back
			// to TLS 1.0 so the request at least reaches the handshake and
			// produces a diagnosable WebException instead of dying here.
			try {
				ServicePointManager::SecurityProtocol = static_cast<SecurityProtocolType>(3072 | 768 | 192); // TLS 1.0, 1.1 and 1.2
			}
			catch (Exception^) {
				try {
					ServicePointManager::SecurityProtocol = static_cast<SecurityProtocolType>(192); // TLS 1.0 only
				}
				catch (Exception^) {
					// Even TLS 1.0 failed - leave the default and let the
					// request itself fail; the completion handler will
					// handle the error.
				}
			}
			// Asynchronous check: DownloadStringAsync returns immediately,
			// so the UI thread is never blocked while the request is in flight.
			// WebClient marshals the completion callback back to the UI thread,
			// so the dialogs below are safe without Invoke.
			WebClient^ client = gcnew WebClient();
			client->DownloadStringCompleted += gcnew DownloadStringCompletedEventHandler(this, &Form1::CheckForUpdate_Completed);
			client->DownloadStringAsync(gcnew Uri("https://raw.githubusercontent.com/hat3k/FLAC-Frontend-H/master/version.txt"));
		}
		catch (Exception^ ex) {
			// Any failure during setup (WebClient ctor, event subscription,
			// URI parsing) is caught here. Reset the guard so future checks
			// are not permanently blocked.
			isCheckingForUpdate = false;
			isManualUpdateCheck = false;
			if (manual) {
				// Manual check: the user explicitly asked, so give them the
				// full diagnostic dialog (Details / Continue / Quit).
				// Background check stays silent.
				System::Windows::Forms::ThreadExceptionDialog^ dlg =
					gcnew System::Windows::Forms::ThreadExceptionDialog(ex);
				if (dlg->ShowDialog(this) == System::Windows::Forms::DialogResult::Abort) {
					Application::Exit();
				}
			}
		}
	}
	private: void CheckForUpdate_Completed(Object^ sender, DownloadStringCompletedEventArgs^ e) {
		isCheckingForUpdate = false;
		bool wasManual = isManualUpdateCheck;
		isManualUpdateCheck = false;
		WebClient^ client = safe_cast<WebClient^>(sender);
		// Dialog content. Exactly one branch below fills these locals
		// (failure report, "no update found" report, or "update available" offer);
		// when the title stays nullptr, no dialog is shown.
		String^ diagTitle = nullptr;
		String^ diagCause = nullptr;
		// Technical details are attached ONLY to failure reports: on the success
		// paths (update offer / already latest) they are noise, so nullptr here
		// means "build the compact dialog without a details box".
		String^ diagDetails = nullptr;
		// 0 = information only (single Close button),
		// 1 = update offer (Open releases page / Ignore this version / Close).
		int diagAction = 0;
		// Version to remember when the user clicks "Ignore this version".
		String^ pendingLatest = nullptr;
		try {
			if (this->IsDisposed) {
				// The form was closed while the request was in flight.
				return;
			}

			// =============================================================
			// 1. FAILURE PATH (network / TLS / HTTP errors)
			// =============================================================
			if (e->Error != nullptr || e->Cancelled) {
				if (wasManual && e->Error != nullptr) {
					System::Exception^ ex = e->Error;
					// --- Structural classification -----------------------
					// Only exception TYPES and stable enum values are inspected
					// (WebExceptionStatus, SocketException.ErrorCode). No exception
					// message text is parsed anywhere, so a wording change in
					// .NET or in a localized Windows can never produce a wrong
					// diagnosis: an unrecognized case falls into the generic
					// branch and still shows the full technical details below.
					String^ cause = nullptr;
					System::Net::WebException^ wex = dynamic_cast<System::Net::WebException^>(ex);
					System::Net::Sockets::SocketException^ sex = dynamic_cast<System::Net::Sockets::SocketException^>(ex);
					if (wex != nullptr) {
						switch (wex->Status) {
						case System::Net::WebExceptionStatus::NameResolutionFailure:
						case System::Net::WebExceptionStatus::ProxyNameResolutionFailure:
							cause = "The update server name could not be resolved.\r\n"
								"Check the internet connection, DNS and proxy settings.";
							break;
						case System::Net::WebExceptionStatus::ConnectFailure:
							cause = "Could not connect to the update server.\r\n"
								"The network may be offline, or a firewall/proxy blocks the connection.";
							break;
						case System::Net::WebExceptionStatus::Timeout:
							cause = "The update server did not respond in time.";
							break;
						case System::Net::WebExceptionStatus::SecureChannelFailure:
						case System::Net::WebExceptionStatus::TrustFailure:
							cause = "The secure (TLS) channel could not be established.\r\n"
								"This Windows version may not support the TLS protocol the server requires.";
							break;
						case System::Net::WebExceptionStatus::SendFailure:
							// A send abort on this stack is the typical signature of a
							// server rejecting the client's TLS handshake (the client
							// could only offer TLS 1.0/1.1). Worded as "usually"
							// because SendFailure can also mean a plain connection reset.
							cause = "The connection was aborted while sending the request.\r\n"
								"On older Windows versions this usually means the server rejected\r\n"
								"the TLS protocol offered by this system.";
							break;
						case System::Net::WebExceptionStatus::ReceiveFailure:
							cause = "The connection was aborted while receiving the response.";
							break;
						case System::Net::WebExceptionStatus::ProtocolError: {
							System::Net::HttpWebResponse^ resp = dynamic_cast<System::Net::HttpWebResponse^>(wex->Response);
							if (resp != nullptr) {
								cause = "The update server returned HTTP error "
									+ ((int)resp->StatusCode).ToString() + " ("
									+ resp->StatusCode.ToString() + ").";
							}
							else {
								cause = "The update server returned a protocol error.";
							}
							break;
						}
						default:
							cause = "The update check failed with a network error\r\n("
								+ wex->Status.ToString() + ").";
							break;
						}
					}
					else if (sex != nullptr) {
						cause = "Network socket error (Winsock code " + sex->ErrorCode.ToString() + ").";
					}
					else if (dynamic_cast<System::NotSupportedException^>(ex) != nullptr) {
						cause = "This system does not support the security protocol (TLS)\r\nrequired to reach the update server.";
					}
					else {
						cause = "The update check failed with an unexpected error.";
					}
					// --- Technical details (failures only) ------------------
					// Full exception chain + status + stack trace, shown as-is.
					// Nothing is interpreted here: this is raw diagnostics for
					// bug reports.
					System::Text::StringBuilder^ tech = gcnew System::Text::StringBuilder();
					tech->AppendLine("Exception chain:");
					System::Exception^ cur = ex;
					int level = 0;
					while (cur != nullptr) {
						tech->AppendLine("  [" + level + "] " + cur->GetType()->FullName + ": " + cur->Message);
						cur = cur->InnerException;
						level++;
					}
					if (wex != nullptr) {
						tech->AppendLine("WebException.Status: " + wex->Status.ToString());
						System::Net::HttpWebResponse^ resp2 = dynamic_cast<System::Net::HttpWebResponse^>(wex->Response);
						if (resp2 != nullptr) {
							tech->AppendLine("HTTP status: " + ((int)resp2->StatusCode).ToString() + " " + resp2->StatusCode.ToString());
						}
					}
					tech->AppendLine();
					tech->AppendLine("Stack trace (outer exception):");
					tech->AppendLine(ex->StackTrace);
					diagTitle = L"Update check failed";
					diagCause = cause +
						"\r\n\r\nYou can check for new versions manually:\r\nhttps://github.com/hat3k/FLAC-Frontend-H/releases";
					diagDetails = tech->ToString();
					diagAction = 0;
				}
				// Background check (or a cancellation): silently ignore.
			}

			// =============================================================
			// 2. SUCCESS PATH (no technical details attached)
			// =============================================================
			else {
				String^ latestFullVersion = nullptr;
				try {
					latestFullVersion = e->Result->Trim();
				}
				catch (Exception^) {
					// Empty or malformed response: nothing to compare.
					latestFullVersion = nullptr;
				}
				if (!String::IsNullOrEmpty(latestFullVersion)) {
					// Get current version from programVersion field
					String^ currentFullVersion = this->programVersion;
					Version^ current = ParseVersion(currentFullVersion);
					Version^ latest = ParseVersion(latestFullVersion);
					bool updateAvailable = (latest != nullptr && current != nullptr && latest > current);
					if (updateAvailable) {
						// A version the user already ignored produces no dialog at all.
						if (!(ignoredVersion != nullptr && ignoredVersion == latestFullVersion)) {
							diagTitle = L"A new version is available";
							diagCause = "A new version of FLAC Frontend-H is available.\r\n\r\n"
								"Current version:\t" + currentFullVersion +
								"\r\nLatest version:\t" + latestFullVersion +
								"\r\n\r\nOpen the releases page, ignore this version, or close this window.";
							diagDetails = nullptr;   // compact dialog, no diagnostics
							diagAction = 1;
							pendingLatest = latestFullVersion;
						}
					}
					else if (wasManual) {
						// Manual check completed successfully but no update found:
						// report it in the SAME window family as every other outcome,
						// so the user gets explicit feedback that the check DID run.
						diagTitle = L"Update check";
						diagCause = "You are running the latest version.\r\n\r\n"
							"Current version:\t" + currentFullVersion +
							"\r\nLatest version:\t" + latestFullVersion;
						diagDetails = nullptr;   // compact dialog, no diagnostics
						diagAction = 0;
					}
					// Background check with no update: silently ignore.
				}
			}

			// =============================================================
			// 3. THE SINGLE DIALOG (details box only when diagDetails != nullptr)
			// =============================================================
			if (diagTitle != nullptr) {
				// --- Compact dialog, built inline ---------------------------
				// No event handlers are needed: the details box is a native
				// read-only TextBox (click + Ctrl+A, Ctrl+C works out of the box)
				// and every button works through its DialogResult. This keeps the
				// whole feature inside this single method, and the same window
				// family now serves the failure report, the "no update" report,
				// the "update available" offer and (separately) the About window.
				System::Windows::Forms::Form^ dlg = gcnew System::Windows::Forms::Form();
				dlg->Text = diagTitle;
				dlg->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
				dlg->MaximizeBox = false;
				dlg->MinimizeBox = false;
				dlg->ShowInTaskbar = false;
				dlg->StartPosition = System::Windows::Forms::FormStartPosition::CenterParent;
				System::Windows::Forms::Label^ lblCause = gcnew System::Windows::Forms::Label();
				lblCause->Location = System::Drawing::Point(12, 12);
				lblCause->AutoSize = true;
				lblCause->MaximumSize = System::Drawing::Size(456, 0);
				lblCause->Text = diagCause;
				dlg->Controls->Add(lblCause);
				int buttonsTop;
				if (diagDetails != nullptr) {
					// Failure report: fixed tall window with the details box.
					dlg->ClientSize = System::Drawing::Size(480, 320);
					System::Windows::Forms::Label^ lblDetails = gcnew System::Windows::Forms::Label();
					lblDetails->Location = System::Drawing::Point(12, lblCause->Bottom + 10);
					lblDetails->AutoSize = true;
					lblDetails->Text = L"Technical details (click inside and press Ctrl+A, Ctrl+C to copy):";
					dlg->Controls->Add(lblDetails);
					System::Windows::Forms::TextBox^ txtDetails = gcnew System::Windows::Forms::TextBox();
					txtDetails->Multiline = true;
					txtDetails->ReadOnly = true;
					txtDetails->ScrollBars = System::Windows::Forms::ScrollBars::Vertical;
					txtDetails->WordWrap = false;
					txtDetails->Location = System::Drawing::Point(12, lblDetails->Bottom + 4);
					txtDetails->Size = System::Drawing::Size(456, System::Math::Max(80, 320 - (lblDetails->Bottom + 4) - 45));
					txtDetails->Text = diagDetails;
					txtDetails->SelectionStart = 0;
					txtDetails->SelectionLength = 0;
					dlg->Controls->Add(txtDetails);
					buttonsTop = 320 - 35;
				}
				else {
					// Success paths: height follows the message, no details box.
					int h = System::Math::Max(140, lblCause->Bottom + 45);
					dlg->ClientSize = System::Drawing::Size(480, h);
					buttonsTop = h - 35;
				}
				System::Windows::Forms::Button^ btnClose = gcnew System::Windows::Forms::Button();
				btnClose->Text = L"Close";
				btnClose->DialogResult = System::Windows::Forms::DialogResult::Cancel;
				btnClose->Size = System::Drawing::Size(75, 23);
				btnClose->Location = System::Drawing::Point(dlg->ClientSize.Width - 87, buttonsTop);
				dlg->Controls->Add(btnClose);
				dlg->CancelButton = btnClose;
				System::Windows::Forms::Button^ btnOpen = nullptr;
				if (diagAction == 1) {
					// Update offer: two extra buttons
					System::Windows::Forms::Button^ btnIgnore = gcnew System::Windows::Forms::Button();
					btnIgnore->Text = L"Ignore this version";
					btnIgnore->DialogResult = System::Windows::Forms::DialogResult::Ignore;
					btnIgnore->Size = System::Drawing::Size(110, 23);
					btnIgnore->Location = System::Drawing::Point(btnClose->Left - 8 - btnIgnore->Width, buttonsTop);
					dlg->Controls->Add(btnIgnore);
					btnOpen = gcnew System::Windows::Forms::Button();
					btnOpen->Text = L"Open releases page";
					btnOpen->DialogResult = System::Windows::Forms::DialogResult::Yes;
					btnOpen->Size = System::Drawing::Size(130, 23);
					btnOpen->Location = System::Drawing::Point(btnIgnore->Left - 8 - btnOpen->Width, buttonsTop);
					dlg->Controls->Add(btnOpen);
					dlg->AcceptButton = btnOpen;
				}
				else {
					dlg->AcceptButton = btnClose;
				}
				// Open with focus on the default button, never inside the details
				// box: no caret, no accidental selection when the dialog appears.
				dlg->ActiveControl = (btnOpen != nullptr) ? btnOpen : btnClose;
				System::Windows::Forms::DialogResult result = dlg->ShowDialog(this);
				if (result == System::Windows::Forms::DialogResult::Yes) {
					// Open releases page
					try {
						Process::Start("https://github.com/hat3k/FLAC-Frontend-H/releases");
					}
					catch (Exception^) {
						// Ignore if no default browser is associated or Process::Start fails
					}
				}
				else if (result == System::Windows::Forms::DialogResult::Ignore) {
					// User chose "Ignore this version"
					ignoredVersion = pendingLatest;
					SaveSettings("settings.txt"); // Save ignored version
				}
				// Cancel/Close: nothing to do.
			}
		}
		catch (Exception^) {
			// Unexpected failure (version parsing, dialog on a disposed form,
			// etc.): stay silent. A failing diagnostics dialog must never
			// become a new crash path of its own.
		}
		finally {
			// Guaranteed disposal of the WebClient on every exit path.
			if (client != nullptr) {
				delete client;
			}
		}
	}
	private: Version^ ParseVersion(String^ versionStr)
	{
		array<String^>^ parts = versionStr->Split(' ');

		if (parts->Length >= 3 && parts[1] == "build")
		{
			int buildNumber;

			if (Int32::TryParse(parts[2], buildNumber))
			{
				return gcnew Version(parts[0] + "." + buildNumber);
			}
		}
		return nullptr;
	}
	private: System::String^ GetFlacVersion() {
		// 'About' must never crash the application: tools/flac.exe may be
		// missing, locked, blocked by antivirus, or fail to start for any
		// reason. Returns nullptr when the version cannot be obtained;
		// the caller decides how to present that.
		Process^ p = nullptr;
		try {
			if (!File::Exists("tools/flac.exe")) {
				return nullptr;
			}
			p = gcnew Process();
			p->StartInfo->FileName = "tools/flac.exe";
			p->StartInfo->Arguments = "--version";
			p->StartInfo->UseShellExecute = false;
			p->StartInfo->RedirectStandardOutput = true;
			p->StartInfo->CreateNoWindow = true;
			p->Start();
			String^ output = p->StandardOutput->ReadToEnd();
			p->WaitForExit();
			if (String::IsNullOrEmpty(output)) {
				return nullptr;
			}
			return output->Trim();
		}
		catch (Exception^) {
			// Any failure (Win32Exception, IOException, ...) is non-fatal here.
			return nullptr;
		}
		finally {
			if (p != nullptr) {
				delete p;
			}
		}
	}
	private: bool IsSupportedAudioFile(String^ path) {
		if (String::IsNullOrEmpty(path)) return false;
		// Long-path-safe getter: BCL Path::GetExtension normalizes the path
		// and may throw PathTooLongException for paths >= 260 characters.
		// GetExtensionSafe already returns the extension in lower case.
		String^ ext = TagReader::GetExtensionSafe(path);
		return (ext == ".wav" || ext == ".flac" || ext == ".ogg" || ext == ".oga" || ext == ".aif" || ext == ".aiff" || ext == ".w64" || ext == ".raw");
	}
	private: bool TryAddFileToList(String^ path) {
		// Reject null/empty input before any further processing.
		if (String::IsNullOrEmpty(path)) {
			return false;
		}

		// Windows XP Explorer passes 8.3 SHORT paths via drag-and-drop (and
		// sometimes via common dialogs) whenever the full path exceeds
		// MAX_PATH (260 chars). In 8.3 form the extension is truncated to
		// 3 chars (.flac -> .FLA), so such files fail the extension check
		// below, and short names would later corrupt output file names.
		// Resolve every path component to its long form first. For paths
		// that are already long this changes nothing.
		String^ resolvedPath = TagReader::GetLongPathSafe(path);

		// GetLongPathSafe returns the input unchanged when it cannot resolve
		// it (e.g. relative path). Guard against a null result as well.
		if (String::IsNullOrEmpty(resolvedPath)) {
			return false;
		}

		// Reject unsupported extensions
		if (!IsSupportedAudioFile(resolvedPath)) {
			return false;
		}

		// If enabled, reject files already in the list.
		// The dictionary is kept up to date regardless of the preference, so enabling
		// it later still prevents adding files that were already loaded.
		if (this->PreferencesDialog->checkBoxDoNotAddDuplicatesToList->Checked &&
			this->loadedFilePaths->ContainsKey(resolvedPath) &&
			this->loadedFilePaths[resolvedPath] > 0) {
			return false;
		}

		// Increment reference count
		if (this->loadedFilePaths->ContainsKey(resolvedPath)) {
			this->loadedFilePaths[resolvedPath]++;
		}
		else {
			this->loadedFilePaths[resolvedPath] = 1;
		}
		this->lstFiles->Items->Add(resolvedPath);
		return true;
	}

	private: System::Void checkCommandLine_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		comboBoxCommandLine->Enabled = checkCommandLine->Checked;
		buttonClearCommandLine->Enabled = checkCommandLine->Checked;
		btnCommandHelp->Enabled = checkCommandLine->Checked;
	}
	private: System::Void buttonClearCommandLine_Click(System::Object^ sender, System::EventArgs^ e) {
		if (Control::ModifierKeys == Keys::Shift) {
			comboBoxCommandLine->Items->Clear();
			comboBoxCommandLine->Text = "";
		}
		else {
			comboBoxCommandLine->Text = "";
		}
		if (comboBoxCommandLine->Enabled) {
			comboBoxCommandLine->Focus();
		}
	}
	private: System::Void btnCommandHelp_Click(System::Object^ sender, System::EventArgs^ e) {
		try {
			Process^ p = gcnew Process();
			p->StartInfo->FileName = "tools/flac.exe";
			p->StartInfo->Arguments = "-h";
			p->StartInfo->UseShellExecute = false;
			p->StartInfo->RedirectStandardOutput = true;
			p->StartInfo->RedirectStandardError = true;
			p->StartInfo->CreateNoWindow = true;

			p->Start();

			String^ output = p->StandardOutput->ReadToEnd();
			String^ error = p->StandardError->ReadToEnd();
			p->WaitForExit();

			if (!String::IsNullOrEmpty(error)) {
				MessageBox::Show("Error launching flac.exe:\n" + error, "Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
				return;
			}

			// Create and configure the help form
			CommandLineHelp^ helpForm = gcnew CommandLineHelp();
			helpForm->SetText(output);

			// Position the help form to the right of the main window
			helpForm->StartPosition = FormStartPosition::Manual;
			helpForm->Location = Point(this->Location.X + this->Width, this->Location.Y);

			// Set height equal to the main window's height
			helpForm->Size = System::Drawing::Size(helpForm->Width, this->Height);

			// Show the help form non-modally (user can interact with both forms)
			helpForm->Show(this);
		}
		catch (Exception^ ex) {
			MessageBox::Show("Failed to open help: " + ex->Message, "Error", MessageBoxButtons::OK, MessageBoxIcon::Error);
		}
	}
	private: System::Void checkCuesheet_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		txtCuesheet->Enabled = checkCuesheet->Checked;
		buttonClearCuesheet->Enabled = checkCuesheet->Checked;
		btnCueSheet->Enabled = checkCuesheet->Checked;
	}
	private: System::Void buttonClearCuesheet_Click(System::Object^ sender, System::EventArgs^ e) {
		txtCuesheet->Clear();
	}
	private: System::Void btnCueSheet_Click(System::Object^ sender, System::EventArgs^ e) {
		if (openCueSheet->ShowDialog() == ::DialogResult::OK) {
			txtCuesheet->Text = openCueSheet->FileName;
		}
	}

		   // --------------------------------//
		   // --- Right column of buttons --- //
		   // --------------------------------//

	private: System::Void btnAdd_Click(System::Object^ sender, System::EventArgs^ e) {
		dlgAddFile->ShowDialog();
	}
	private: System::Void dlgAddFile_FileOk(System::Object^ sender, System::ComponentModel::CancelEventArgs^ e) {
		// Defensive: OpenFileDialog can return non-standard names if the user types them manually or pastes a path.
		for each (String ^ filePath in dlgAddFile->FileNames) {
			TryAddFileToList(filePath);
		}
	}
	private: System::Void btnClear_Click(System::Object^ sender, System::EventArgs^ e) {
		lstFiles->Items->Clear();
		this->loadedFilePaths->Clear();
	}
	private: System::Void btnRemove_Click(System::Object^ sender, System::EventArgs^ e) {
		if (lstFiles->SelectedIndex < 0) return;

		String^ path = lstFiles->SelectedItem->ToString();

		// Decrement reference count; drop the key when the last copy is gone.
		if (this->loadedFilePaths->ContainsKey(path)) {
			this->loadedFilePaths[path]--;
			if (this->loadedFilePaths[path] <= 0) {
				this->loadedFilePaths->Remove(path);
			}
		}

		// RemoveAt(index) removes exactly the entry the user selected,
		// unlike Remove(value) which removes the first match.
		lstFiles->Items->RemoveAt(lstFiles->SelectedIndex);
	}
	private: System::Void btnViewTags_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// === 1. Early exit checks ===
		if (lstFiles->Items->Count == 0) {
			MessageBox::Show(
				"No files in the list to view tags from.",
				"No files",
				MessageBoxButtons::OK,
				MessageBoxIcon::Information);
			return;
		}

		this->Cursor = Cursors::WaitCursor;
		try
		{
			// === 2. Collect and deduplicate files ===
			List<String^>^ fileList = gcnew List<String^>();
			Dictionary<String^, bool>^ seenFiles =
				gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);
			for each (String ^ f in lstFiles->Items) {
				if (seenFiles->ContainsKey(f)) {
					continue;
				}
				seenFiles->Add(f, true);
				fileList->Add(f);
			}

			if (fileList->Count == 0) {
				MessageBox::Show(
					"No files in the list to view tags from.",
					"No files",
					MessageBoxButtons::OK,
					MessageBoxIcon::Information);
				return;
			}

			// Apply the parallel tag reading preference for this batch operation.
			TagReader::UseParallelTagReading = this->PreferencesDialog->checkBoxPreferences_Parallel_Tags_Reading->Checked;

			// === 3. Read tags ONCE, then reuse the cache for both reports ===
			//
			// Before this change, BuildTagReport() and GroupByTags() each read
			// every file again, doubling the I/O for the whole list. With
			// ReadTagsCache() the files are opened exactly once, and both the
			// tag report and the album grouping work from the same in-memory
			// dictionary.
			Dictionary<String^, Dictionary<String^, String^>^>^ tagCache =
				TagReader::ReadTagsCache(fileList);

			// PART 1: TAG REPORT (from cache, no additional I/O)
			String^ tagOutputText =
				TagReader::BuildTagReportFromCache(fileList, tagCache);

			// PART 2: ALBUM GROUPING REPORT (from the same cache, no additional I/O)
			AlbumGroupingResult^ grouping =
				TagReader::GroupByTagsFromCache(fileList, tagCache);
			String^ groupOutputText =
				TagReader::BuildReport(grouping, false);

			// === 4. Show the combined TagViewer (non-modal, centered manually) ===
			TagViewer^ viewer = gcnew TagViewer();
			viewer->SetText(tagOutputText);
			viewer->SetAlbumGroupsText(groupOutputText);
			viewer->ApplyMode(
				TagViewer::ViewerMode::ViewOnly,
				TagViewer::InitialTab::Tags,
				"Tag Viewer");
			viewer->StartPosition = FormStartPosition::Manual;

			int centerX = this->Left + (this->Width - viewer->Width) / 2;
			int centerY = this->Top + (this->Height - viewer->Height) / 2;
			viewer->Location = System::Drawing::Point(centerX, centerY);
			viewer->Show(this);
		}
		catch (Exception^ ex)
		{
			MessageBox::Show(
				"Error viewing tags: " + ex->Message,
				"Error",
				MessageBoxButtons::OK,
				MessageBoxIcon::Error);
		}
		finally
		{
			this->Cursor = Cursors::Default;
		}
	}
	private: System::Void btnAdvanced_Click(System::Object^ sender, System::EventArgs^ e) {
		AdvDialog->ShowDialog();
	}
	private: System::Void buttonPreferences_Click(System::Object^ sender, System::EventArgs^ e) {
		if (PreferencesDialog->ShowDialog() == ::DialogResult::OK)
		{
			SaveSettings("settings.txt");
		}
	}
	private: System::Void btnHelp_Click(System::Object^ sender, System::EventArgs^ e) {
		ttHelp->Show("Place your mouse pointer over a specific option to get more information", btnHelp);
	}
	private: System::Void btnAbout_Click(System::Object^ sender, System::EventArgs^ e) {
		// GetFlacVersion() never throws; nullptr means the tool is unavailable.
		String^ flacVersion = GetFlacVersion();
		if (String::IsNullOrEmpty(flacVersion)) {
			flacVersion = "not available";
		}
		// About window in the same style as the update-check dialogs: a small
		// fixed form centered over the main window instead of a MessageBox.
		System::Windows::Forms::Form^ aboutDlg = gcnew System::Windows::Forms::Form();
		aboutDlg->Text = L"About";
		aboutDlg->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedDialog;
		aboutDlg->MaximizeBox = false;
		aboutDlg->MinimizeBox = false;
		aboutDlg->ShowInTaskbar = false;
		aboutDlg->StartPosition = System::Windows::Forms::FormStartPosition::CenterParent;
		System::Windows::Forms::Label^ lblAbout = gcnew System::Windows::Forms::Label();
		lblAbout->Location = System::Drawing::Point(12, 12);
		lblAbout->AutoSize = true;
		lblAbout->MaximumSize = System::Drawing::Size(456, 0);
		lblAbout->Text = "FLAC Frontend-H v" + this->programVersion +
			"\r\nUsing FLAC version: " + flacVersion +
			"\r\n\r\nProject homepage:\r\nhttps://github.com/hat3k/FLAC-Frontend-H";
		aboutDlg->Controls->Add(lblAbout);
		int h = System::Math::Max(140, lblAbout->Bottom + 45);
		aboutDlg->ClientSize = System::Drawing::Size(480, h);
		int buttonsTop = h - 35;
		System::Windows::Forms::Button^ btnClose = gcnew System::Windows::Forms::Button();
		btnClose->Text = L"Close";
		btnClose->DialogResult = System::Windows::Forms::DialogResult::Cancel;
		btnClose->Size = System::Drawing::Size(75, 23);
		btnClose->Location = System::Drawing::Point(aboutDlg->ClientSize.Width - 87, buttonsTop);
		aboutDlg->Controls->Add(btnClose);
		System::Windows::Forms::Button^ btnHome = gcnew System::Windows::Forms::Button();
		btnHome->Text = L"Open homepage";
		btnHome->DialogResult = System::Windows::Forms::DialogResult::Yes;
		btnHome->Size = System::Drawing::Size(110, 23);
		btnHome->Location = System::Drawing::Point(btnClose->Left - 8 - btnHome->Width, buttonsTop);
		aboutDlg->Controls->Add(btnHome);
		aboutDlg->AcceptButton = btnHome;
		aboutDlg->CancelButton = btnClose;
		aboutDlg->ActiveControl = btnHome;
		if (aboutDlg->ShowDialog(this) == System::Windows::Forms::DialogResult::Yes) {
			try {
				Process::Start("https://github.com/hat3k/FLAC-Frontend-H");
			}
			catch (Exception^ ex) {
				MessageBox::Show(
					"Failed to open the browser:\n" + ex->Message,
					"Error",
					MessageBoxButtons::OK,
					MessageBoxIcon::Error);
			}
		}
	}

		   // -----------------------------------//
		   // --- Setting fields interaction --- //
		   // -----------------------------------//

	private: System::Void tbLevel_ValueChanged(System::Object^ sender, System::EventArgs^ e) {
		textLevel->Text = tbLevel->Value.ToString();
	}
	private: System::Void trackBarR_ValueChanged(System::Object^ sender, System::EventArgs^ e) {
		textBoxR->Text = trackBarR->Value.ToString();
	}
	private: System::Void chkReplayGain_CheckStateChanged(System::Object^ sender, System::EventArgs^ e) {
		bool enabled = chkReplayGain->Checked;
		chkReplayGainAlbum->Enabled = enabled;
		chkReplayGainAlbum_CheckStateChanged(chkReplayGainAlbum, nullptr);
	}
	private: System::Void chkReplayGainAlbum_CheckStateChanged(System::Object^ sender, System::EventArgs^ e) {
		bool enabled = chkReplayGain->Checked && chkReplayGainAlbum->Checked;
		radioButtonReplayGainAlbum_By_List->Enabled = enabled;
		radioButtonReplayGainAlbum_By_Folder->Enabled = enabled;
		radioButtonReplayGainAlbum_By_Tags->Enabled = enabled;
	}

		   // ---------------------------------//
		   // --- Output directory buttons --- //
		   // ---------------------------------//

	private: System::Void btnSelectDirectory_Click(System::Object^ sender, System::EventArgs^ e) {
		// Restore the last selected directory so the dialog opens where the user left off.
		if (!String::IsNullOrEmpty(lastOutputDirectory) && Directory::Exists(lastOutputDirectory)) {
			dlgOutputDirectory->SelectedPath = lastOutputDirectory;
		}
		else if (!String::IsNullOrEmpty(txtOutputDirectory->Text) &&
			txtOutputDirectory->Text != "<< Same as input directory >>" &&
			Directory::Exists(txtOutputDirectory->Text)) {
			dlgOutputDirectory->SelectedPath = txtOutputDirectory->Text;
		}

		if (dlgOutputDirectory->ShowDialog() == ::DialogResult::OK &&
			!String::IsNullOrEmpty(dlgOutputDirectory->SelectedPath)) {
			txtOutputDirectory->Text = dlgOutputDirectory->SelectedPath;
			lastOutputDirectory = dlgOutputDirectory->SelectedPath;
			SaveSettings("settings.txt");
		}
	}
	private: System::Void btnOutputDirSameAsInput_Click(System::Object^ sender, System::EventArgs^ e) {
		txtOutputDirectory->Text = "<< Same as input directory >>";
	}

		   // ----------------------------//
		   // --- Last row of buttons --- //
		   // ----------------------------//

	private: System::Void btnEncode_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// === 1. Early exit checks ===
		int numberOfFiles = lstFiles->Items->Count;
		if (numberOfFiles == 0) {
			return;
		}

		if (chkReplayGain->Checked == true && chkOggFlac->Checked == true) {
			MessageBox::Show(
				"Adding ReplayGain to OGG-FLAC files is currently not supported",
				"No ReplayGain with Ogg",
				MessageBoxButtons::OK,
				MessageBoxIcon::Error);
			return;
		}

		if (checkCuesheet->Checked == true && !String::IsNullOrEmpty(txtCuesheet->Text) && numberOfFiles > 1) {
			MessageBox::Show(
				"Cuesheet can only be embedded into a single file. "
				"Please keep one audio file in the list.",
				"Cuesheet requires single file",
				MessageBoxButtons::OK,
				MessageBoxIcon::Warning);
			return;
		}

		// === 2. Tool paths and constants ===
		String^ command = "tools/flac.exe";
		String^ args = "";
		String^ ext = ".flac";
		COORD consoleSize = { 80, 8000 };
		const int MAX_CMD_LENGTH = 32500; // Real CreateProcess limit is 32767; 32500 leaves headroom.
		bool isCustomOutputDir = (txtOutputDirectory->Text != "<< Same as input directory >>");

		// Pre-flight existence check, consistent with the rest of the
		// pre-flight logic. The directory may have been deleted, renamed, or
		// the removable/network volume may have gone away since it was picked.
		// Without this check every file fails one flac.exe launch at a time.
		// Uses the long-path-safe helper instead of Directory::Exists, like
		// every other path check in the project. An empty text box also lands
		// here, because isCustomOutputDir is true for it.
		if (isCustomOutputDir && !TagReader::DirectoryExistsSafe(txtOutputDirectory->Text)) {
			MessageBox::Show(
				this,
				"The output directory does not exist:\r\n" + txtOutputDirectory->Text +
				"\r\n\r\nSelect an existing directory and try again.",
				"Output directory not found",
				MessageBoxButtons::OK,
				MessageBoxIcon::Error);
			return;
		}

		// flac.exe refuses --output-prefix together with -o
		// ("--output-prefix conflicts with -o/--output-name"), and a custom
		// output directory is implemented via per-file -o. The prefix has to
		// be dropped; tell the user instead of silently ignoring their option.
		if (checkBoxAddPrefix->Checked && isCustomOutputDir) {
			System::Windows::Forms::DialogResult prefixResult = MessageBox::Show(
				this,
				"The option \"Add a prefix to output filename\" is ignored when a "
				"custom output directory is selected (flac.exe does not allow "
				"--output-prefix together with -o).\r\n\r\n"
				"Click YES to continue without the prefix, or NO to cancel.",
				"Output prefix will be ignored",
				MessageBoxButtons::YesNo,
				MessageBoxIcon::Warning);
			if (prefixResult != System::Windows::Forms::DialogResult::Yes) {
				return;
			}
		}

		String^ flacExePath = Path::GetFullPath("tools/flac.exe");
		String^ metaflacExePath = Path::GetFullPath("tools/metaflac.exe");
		int flacExePrefixLen = flacExePath->Length + 3;
		int metaflacExePrefixLen = metaflacExePath->Length + 3;

		// metaflac argument prefix - chosen once, reused for pre-flight and execution.
		String^ metaArgsPrefix;
		if (this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked == false) {
			metaArgsPrefix = "--preserve-modtime --add-replay-gain ";
		}
		else {
			metaArgsPrefix = "--add-replay-gain ";
		}

		// === 3. Build command-line arguments ===
		args += "-" + tbLevel->Value.ToString() + " ";
		if (chkVerify->Checked == true) args += "-V ";
		if (checkBoxOptionE->Checked == true) args += "-e ";
		if (checkBoxOptionP->Checked == true) args += "-p ";
		if (checkBoxNoPadding->Checked == true) args += "--no-padding ";
		if (checkBoxOverwrite->Checked == true) args += "-f ";
		if (checkBoxOptionMT->Checked == true) args += "-j" + textBoxMT->Text + " ";
		if (checkBoxOptionR->Checked == true) args += "-r" + textBoxR->Text + " ";
		if (checkBoxAddPrefix->Checked == true && !isCustomOutputDir) args += "--output-prefix=" + textBoxPrefixUser->Text + " ";
		if (chkDeleteInput->Checked == true) args += "--delete-input-file ";
		if (chkKeepForeign->Checked == true) args += "--keep-foreign-metadata ";
		if (chkOggFlac->Checked == true) {
			args += "--ogg "; ext = ".oga";
		}
		if (chkIgnoreChunkSize->Checked == true) args += "--ignore-chunk-sizes ";
		if (checkCuesheet->Checked == true && !String::IsNullOrEmpty(txtCuesheet->Text)) args += "--cuesheet \"" + txtCuesheet->Text + "\" ";
		if (this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked == true) args += "--no-preserve-modtime ";
		if (checkCommandLine->Checked == true && !String::IsNullOrEmpty(comboBoxCommandLine->Text)) args += comboBoxCommandLine->Text + " ";

		bool need_Track_ReplayGain = chkReplayGain->Checked && !chkReplayGainAlbum->Checked;
		bool need_Album_ReplayGain = chkReplayGain->Checked && chkReplayGainAlbum->Checked;
		bool useListGrouping = need_Album_ReplayGain && radioButtonReplayGainAlbum_By_List->Checked;
		bool useFolderGrouping = need_Album_ReplayGain && radioButtonReplayGainAlbum_By_Folder->Checked;
		bool useTagGrouping = need_Album_ReplayGain && radioButtonReplayGainAlbum_By_Tags->Checked;

		// Validate Album Gain grouping mode selection
		if (need_Album_ReplayGain) {
			int selectedModes = 0;
			if (useListGrouping) selectedModes++;
			if (useFolderGrouping) selectedModes++;
			if (useTagGrouping) selectedModes++;

			if (selectedModes == 0) {
				MessageBox::Show(
					"Album ReplayGain is enabled, but no grouping mode is selected.\r\n"
					"Please choose Folder, Tag, or List.",
					"No Album Gain grouping mode",
					MessageBoxButtons::OK,
					MessageBoxIcon::Warning);
				return;
			}

			if (selectedModes > 1) {
				MessageBox::Show(
					"More than one Album ReplayGain grouping mode is selected.\r\n"
					"Please choose exactly one mode.",
					"Invalid Album Gain grouping mode",
					MessageBoxButtons::OK,
					MessageBoxIcon::Warning);
				return;
			}
		}

		// === 4. Collect and deduplicate files ===
		List<String^>^ fileList = gcnew List<String^>();
		Dictionary<String^, bool>^ seenFiles = gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);
		for each (String ^ filePath in lstFiles->Items) {
			if (seenFiles->ContainsKey(filePath)) {
				continue;
			}
			seenFiles->Add(filePath, true);
			fileList->Add(filePath);
		}

		if (fileList->Count == 0) {
			MessageBox::Show(
				"No files in the list to process.",
				"No files",
				MessageBoxButtons::OK,
				MessageBoxIcon::Information);
			return;
		}

		// Apply the parallel tag reading preference for tag grouping and preview.
		TagReader::UseParallelTagReading = this->PreferencesDialog->checkBoxPreferences_Parallel_Tags_Reading->Checked;

		// === 5. Read tags ONCE (only when Album Gain by Tags is requested) ===
		//
		// The cache is reused both for GroupByTagsFromCache (STEP 6) and for
		// the optional preview before encode (STEP 10). Before this change,
		// GroupByTags() and BuildTagReport() each read every file again,
		// doubling the I/O for the whole list when preview was enabled.
		//
		// For Album Gain by List/Folder the tags are not needed, so the cache
		// stays null and no file is opened for tags.
		Dictionary<String^, Dictionary<String^, String^>^>^ tagCache = nullptr;
		if (useTagGrouping) {
			tagCache = TagReader::ReadTagsCache(fileList);
		}

		// === 6. Group files (only needed when Album Gain is requested) ===
		Dictionary<String^, List<String^>^>^ albumGroups =
			gcnew Dictionary<String^, List<String^>^>();

		AlbumGroupingResult^ grouping = nullptr;

		if (need_Album_ReplayGain) {
			if (useListGrouping) {
				grouping = TagReader::GroupByList(fileList);
			}
			else if (useFolderGrouping) {
				grouping = TagReader::GroupByFolder(fileList);
			}
			else if (useTagGrouping) {
				grouping = TagReader::GroupByTagsFromCache(fileList, tagCache);
			}
			albumGroups = grouping->Groups;
		}
		else {
			// No Album Gain: one big batch for processing efficiency.
			albumGroups["<Batch>"] = fileList;
		}

		// === 7. Precompute output paths and detect conflicts ===
		//
		// The conflict key is the PreparePathForIo-normalized output path:
		//   - adds "\\?\" prefix (so long paths work),
		//   - keeps trailing spaces and dots (so "1.flac " and "1.flac" are
		//     different keys unless they refer to the same physical file after
		//     Win32 path parsing).
		// The dictionary itself is OrdinalIgnoreCase, so "1.FLAC" and "1.flac"
		// collide — which is what we want on Windows.
		Dictionary<String^, String^>^ outputPaths =
			gcnew Dictionary<String^, String^>();
		Dictionary<String^, List<String^>^>^ pathConflicts =
			gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

		for each (String ^ filePath in fileList) {
			String^ outputPath;
			if (isCustomOutputDir) {
				String^ fileName = Path::GetFileName(filePath);
				outputPath = Path::Combine(txtOutputDirectory->Text, Path::ChangeExtension(fileName, ext));
			}
			else {
				outputPath = Path::ChangeExtension(filePath, ext);
			}

			outputPaths[filePath] = outputPath;

			String^ conflictKey = TagReader::PreparePathForIo(outputPath);

			if (!pathConflicts->ContainsKey(conflictKey)) {
				pathConflicts->Add(conflictKey, gcnew List<String^>());
			}
			pathConflicts[conflictKey]->Add(filePath);
		}

		// === 8. Report file-name conflicts ===
		//
		// The check runs regardless of output directory and regardless of
		// ReplayGain. Both "1.wav" + "1.flac" in one folder and
		// "Album1\01.flac" + "Album2\01.flac" in a shared output folder map
		// to the same output name and would silently overwrite each other.
		// ReplayGain only affects the wording of the message, not the fact
		// that the check runs.
		bool hasConflicts = false;
		System::Text::StringBuilder^ conflictList = gcnew System::Text::StringBuilder();
		for each (KeyValuePair<String^, List<String^>^> entry in pathConflicts) {
			if (entry.Value->Count > 1) {
				hasConflicts = true;
				conflictList->AppendFormat("  {0}\r\n", entry.Key);
				for each (String ^ f in entry.Value) {
					conflictList->AppendFormat("    <- {0}\r\n", f);
				}
			}
		}

		if (hasConflicts) {
			System::Windows::Forms::DialogResult dialogResult;

			if (need_Album_ReplayGain) {
				dialogResult = MessageBox::Show(
					"File name conflicts detected:\r\n\r\n" +
					conflictList->ToString() +
					"\r\nThese files map to the same output name and would overwrite each other.\r\n"
					"Album ReplayGain cannot be calculated correctly for overwritten files.\r\n\r\n"
					"Click YES to continue WITHOUT Album Gain (Track Gain only).\r\n"
					"Click NO to cancel the operation and fix the conflicts manually.",
					"File name conflicts detected",
					MessageBoxButtons::YesNo,
					MessageBoxIcon::Warning);

				if (dialogResult == System::Windows::Forms::DialogResult::No) {
					return;
				}
				need_Album_ReplayGain = false;
				need_Track_ReplayGain = true;
			}
			else {
				dialogResult = MessageBox::Show(
					"File name conflicts detected:\r\n\r\n" +
					conflictList->ToString() +
					"\r\nThese files map to the same output name and would overwrite each other.\r\n"
					"Only the last encoded file of each group would remain.\r\n\r\n"
					"Click YES to continue and overwrite the earlier files.\r\n"
					"Click NO to cancel the operation and fix the conflicts manually.",
					"File name conflicts detected",
					MessageBoxButtons::YesNo,
					MessageBoxIcon::Warning);

				if (dialogResult != System::Windows::Forms::DialogResult::Yes) {
					return;
				}
			}
		}

		// === 9. Pre-flight check for Album Gain groups ===
		List<String^>^ skippedAlbumGainGroups = gcnew List<String^>();
		Dictionary<String^, bool>^ flacHandlesAlbumGain = gcnew Dictionary<String^, bool>();

		if (need_Album_ReplayGain) {
			System::Text::StringBuilder^ groupList = gcnew System::Text::StringBuilder();
			bool anyTooLong = false;
			const int REPLAY_GAIN_FLAG_LEN = 14;

			for each (KeyValuePair<String^, List<String^>^> group in albumGroups) {
				int flacLen = flacExePrefixLen + args->Length + REPLAY_GAIN_FLAG_LEN;
				for each (String ^ filePath in group.Value) flacLen += filePath->Length + 3;

				int metaLen = metaflacExePrefixLen + metaArgsPrefix->Length;
				for each (String ^ filePath in group.Value) metaLen += outputPaths[filePath]->Length + 3;

				if (!isCustomOutputDir && flacLen <= MAX_CMD_LENGTH) {
					flacHandlesAlbumGain[group.Key] = true;
				}
				else if (metaLen <= MAX_CMD_LENGTH) {
					flacHandlesAlbumGain[group.Key] = false;
				}
				else {
					anyTooLong = true;
					flacHandlesAlbumGain[group.Key] = false;
					skippedAlbumGainGroups->Add(group.Key);
					groupList->Append("  ");
					groupList->Append(group.Key);
					groupList->Append("  (");
					groupList->Append(group.Value->Count.ToString());
					groupList->Append(" files)\r\n");
					groupList->Append("    flac command line:     ~");
					groupList->Append(flacLen.ToString());
					groupList->Append(" characters\r\n");
					groupList->Append("    metaflac command line: ~");
					groupList->Append(metaLen.ToString());
					groupList->Append(" characters\r\n");
				}
			}

			if (anyTooLong) {
				System::Windows::Forms::DialogResult dialogResult = MessageBox::Show(
					"Album ReplayGain cannot be calculated for the following groups:\r\n\r\n" +
					groupList->ToString() +
					"\r\nBoth flac and metaflac command lines exceed the Windows command-line limit.\r\n\r\n"
					"All files of an album must be passed in a single command for Album Gain.\r\n"
					"Neither flac.exe nor metaflac.exe can do this within the Windows limit.\r\n\r\n"
					"Click YES to continue WITHOUT ReplayGain for these groups.\r\n"
					"Click NO to cancel the entire operation.",
					"Album ReplayGain impossible",
					MessageBoxButtons::YesNo,
					MessageBoxIcon::Warning);
				if (dialogResult == System::Windows::Forms::DialogResult::No) {
					return;
				}
			}
		}

		// === 10. Optional preview before encode (Tag mode only) ===
		//
		// The preview uses the SAME tag cache as GroupByTagsFromCache (STEP 6),
		// so enabling the preview does not re-read any file. If the cache was
		// not built (e.g. Album Gain by Folder / List), the preview branch is
		// not reached because useTagGrouping is false.
		if (useTagGrouping && grouping != nullptr && this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Window->Checked) {
			String^ previewTagsOutputText = TagReader::BuildTagReportFromCache(fileList, tagCache);
			String^ previewOutputText = TagReader::BuildReport(grouping, true);

			TagViewer^ preview = gcnew TagViewer();
			preview->SetText(previewTagsOutputText);
			preview->SetAlbumGroupsText(previewOutputText);
			preview->ApplyMode(TagViewer::ViewerMode::PreviewBeforeEncode, TagViewer::InitialTab::AlbumGroups, "Preview before encode");
			preview->StartPosition = FormStartPosition::CenterParent;

			System::Windows::Forms::DialogResult previewResult = preview->ShowDialog(this);
			if (previewResult != System::Windows::Forms::DialogResult::OK) {
				// User cancelled - abort the whole encode.
				return;
			}
		}

		// === 11. Strip read-only attributes (pre-flight) ===
		//
		// Attempt to clear the read-only bit from input and output files when
		// the corresponding preference is enabled. This runs regardless of
		// whether -f or --delete-input-file are set.
		//
		// Failures are silently ignored; flac.exe will report the actual I/O
		// error later if it still cannot write/delete the file.
		{
			bool dontPreserve = this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked;
			bool stripInput = dontPreserve && this->PreferencesDialog->checkBoxStripReadOnlyInput->Checked;
			bool stripOutput = dontPreserve && this->PreferencesDialog->checkBoxStripReadOnlyOutput->Checked;

			if (stripInput || stripOutput) {
				for each (String ^ filePath in fileList) {
					if (stripInput) {
						TagReader::TryClearReadOnlyAttribute(filePath);
					}
					if (stripOutput) {
						String^ outPath = outputPaths[filePath];
						if (TagReader::FileExistsSafe(outPath)) {
							TagReader::TryClearReadOnlyAttribute(outPath);
						}
					}
				}
			}
		}

		// === 12. Console ===
		FreeConsole();
		AllocConsole();
		SetConsoleScreenBufferSize(GetStdHandle(STD_OUTPUT_HANDLE), consoleSize);
		StreamWriter^ standardOutput = gcnew StreamWriter(System::Console::OpenStandardOutput());
		standardOutput->AutoFlush = true;
		System::Console::SetOut(standardOutput);
		System::Console::SetError(standardOutput);

		// === 13. Process each album group ===
		for each (KeyValuePair<String^, List<String^>^> group in albumGroups) {
			List<String^>^ files = group.Value;
			List<String^>^ encodedFiles = gcnew List<String^>();
			bool batchFailed = false;

			if (isCustomOutputDir) {
				// Custom output directory - encode each file separately with -o.
				for each (String ^ filePath in files) {
					String^ outputPath = outputPaths[filePath];
					String^ fileArgs = args;
					if (need_Track_ReplayGain) {
						fileArgs += "--replay-gain ";
					}

					Process^ p = gcnew Process();
					p->StartInfo->FileName = command;
					p->StartInfo->Arguments = fileArgs + "-o \"" + outputPath + "\" \"" + filePath + "\"";
					p->StartInfo->UseShellExecute = false;
					p->Start();
					try {
						p->PriorityClass = GetSelectedPriority();
					}
					catch (Exception^) {
					}
					p->WaitForExit();

					if (p->ExitCode == 0) {
						encodedFiles->Add(outputPath);
					}
					else {
						batchFailed = true;
					}
					delete p;
				}
			}
			else if (need_Album_ReplayGain && flacHandlesAlbumGain->ContainsKey(group.Key) && flacHandlesAlbumGain[group.Key]) {
				// Strategy A: flac handles Track+Album Gain in a single call.
				String^ groupArgs = args + "--replay-gain ";
				String^ fileListStr = "";
				for each (String ^ filePath in files) {
					fileListStr += "\"" + filePath + "\" ";
				}

				Process^ p = gcnew Process();
				p->StartInfo->FileName = command;
				p->StartInfo->Arguments = groupArgs + fileListStr;
				p->StartInfo->UseShellExecute = false;
				p->Start();
				try {
					p->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				p->WaitForExit();

				if (p->ExitCode == 0) {
					for each (String ^ filePath in files) {
						encodedFiles->Add(outputPaths[filePath]);
					}
				}
				else {
					batchFailed = true;
				}
				delete p;
			}
			else if (need_Track_ReplayGain) {
				// Track Gain only - encode one by one.
				for each (String ^ filePath in files) {
					Process^ p = gcnew Process();
					p->StartInfo->FileName = command;
					p->StartInfo->Arguments = args + "--replay-gain \"" + filePath + "\"";
					p->StartInfo->UseShellExecute = false;
					p->Start();
					try {
						p->PriorityClass = GetSelectedPriority();
					}
					catch (Exception^) {
					}
					p->WaitForExit();

					if (p->ExitCode == 0) {
						encodedFiles->Add(outputPaths[filePath]);
					}
					delete p;
				}
			}
			else {
				// Strategy B: batch encoding + metaflac for Album Gain (or no RG at all).
				String^ currentBatchArgs = args;
				for each (String ^ filePath in files) {
					String^ fileArg = "\"" + filePath + "\" ";
					if (flacExePrefixLen + currentBatchArgs->Length + fileArg->Length > MAX_CMD_LENGTH) {
						Process^ p = gcnew Process();
						p->StartInfo->FileName = command;
						p->StartInfo->Arguments = currentBatchArgs;
						p->StartInfo->UseShellExecute = false;
						p->Start();
						try {
							p->PriorityClass = GetSelectedPriority();
						}
						catch (Exception^) {
						}
						p->WaitForExit();

						if (p->ExitCode != 0) {
							batchFailed = true;
						}
						delete p;
						currentBatchArgs = args;
					}
					currentBatchArgs += fileArg;
				}
				if (currentBatchArgs != args) {
					Process^ p = gcnew Process();
					p->StartInfo->FileName = command;
					p->StartInfo->Arguments = currentBatchArgs;
					p->StartInfo->UseShellExecute = false;
					p->Start();
					try {
						p->PriorityClass = GetSelectedPriority();
					}
					catch (Exception^) {
					}
					p->WaitForExit();

					if (p->ExitCode != 0) {
						batchFailed = true;
					}
					delete p;
				}
				for each (String ^ filePath in files) {
					encodedFiles->Add(outputPaths[filePath]);
				}
			}

			// === Apply Album Gain for this group if required ===
			if (need_Album_ReplayGain && encodedFiles->Count > 0) {
				if (skippedAlbumGainGroups->Contains(group.Key)) {
					Console::WriteLine("");
					Console::WriteLine("Skipping ReplayGain for group (per user choice): " + group.Key);
					continue;
				}
				if (flacHandlesAlbumGain->ContainsKey(group.Key) && flacHandlesAlbumGain[group.Key]) {
					Console::WriteLine("");
					Console::WriteLine("Album ReplayGain was added by flac.exe for group: " + group.Key);
					continue;
				}
				if (batchFailed) {
					Console::WriteLine("");
					Console::WriteLine("WARNING: One or more files failed to encode in group: " + group.Key);
					Console::WriteLine("Album Gain will NOT be calculated (would be incorrect for incomplete album).");
					Console::WriteLine("");
					continue;
				}

				Console::WriteLine("");
				Console::WriteLine("Now adding Album ReplayGain via metaflac for group: " + group.Key);
				String^ metaFileArgs = metaArgsPrefix;
				for each (String ^ flacPath in encodedFiles) {
					metaFileArgs += "\"" + flacPath + "\" ";
				}

				Process^ pMeta = gcnew Process();
				pMeta->StartInfo->FileName = "tools/metaflac.exe";
				pMeta->StartInfo->Arguments = metaFileArgs;
				pMeta->StartInfo->UseShellExecute = false;
				pMeta->Start();
				try {
					pMeta->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				pMeta->WaitForExit();
				delete pMeta;
			}
		}

		// === 14. Pause and close console ===
		Process^ pPause = gcnew Process();
		pPause->StartInfo->FileName = "cmd";
		pPause->StartInfo->Arguments = "/c PAUSE";
		pPause->StartInfo->UseShellExecute = false;
		pPause->Start();
		pPause->WaitForExit();
		delete pPause;
		FreeConsole();
	}
	private: System::Void btnDecode_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// === 1. Early exit checks ===
		int numberOfFiles = lstFiles->Items->Count;
		if (numberOfFiles == 0) {
			return;
		}

		// === 2. Tool paths and constants ===
		String^ command = "tools/flac.exe";
		String^ args = "-d ";
		String^ ext = ".wav";
		COORD consoleSize = { 80, 8000 };
		const int MAX_CMD_LENGTH = 32500; // Real CreateProcess limit is 32767; 32500 leaves headroom.
		bool isCustomOutputDir = (txtOutputDirectory->Text != "<< Same as input directory >>");

		// Pre-flight existence check, same as in btnEncode_Click. Uses
		// the long-path-safe helper instead of Directory::Exists, like every
		// other path check in the project. An empty text box also lands here.
		if (isCustomOutputDir && !TagReader::DirectoryExistsSafe(txtOutputDirectory->Text)) {
			MessageBox::Show(
				this,
				"The output directory does not exist:\r\n" + txtOutputDirectory->Text +
				"\r\n\r\nSelect an existing directory and try again.",
				"Output directory not found",
				MessageBoxButtons::OK,
				MessageBoxIcon::Error);
			return;
		}
		String^ flacExePath = Path::GetFullPath("tools/flac.exe");
		int flacExePrefixLen = flacExePath->Length + 3;

		// === 3. Build command-line arguments ===
		if (chkDeleteInput->Checked == true) args += "--delete-input-file ";
		if (chkKeepForeign->Checked == true) args += "--keep-foreign-metadata ";
		if (chkOggFlac->Checked == true) args += "--ogg ";
		if (chkDecodeThroughErrors->Checked == true) args += "-F ";
		if (checkBoxOverwrite->Checked == true) args += "-f ";
		if (this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked == true) args += "--no-preserve-modtime ";
		if (checkCommandLine->Checked == true && !String::IsNullOrEmpty(comboBoxCommandLine->Text)) args += comboBoxCommandLine->Text + " ";

		// === 4. Collect files to decode ===
		//
		// Only compressed formats can be decoded by `flac.exe -d`:
		//   .flac   - native FLAC
		//   .oga    - Ogg FLAC (also Ogg Opus/Speex, but flac.exe only decodes Ogg FLAC)
		//   .ogg    - Ogg Vorbis (flac.exe can decode Ogg FLAC stored with .ogg
		//             extension; it does NOT decode Ogg Vorbis, but we cannot
		//             tell them apart without opening the file, so we let
		//             flac.exe report the error itself)
		//
		// Uncompressed formats (.wav, .aif/.aiff, .w64, .raw) cannot be decoded.
		//
		// For each candidate we:
		//   - deduplicate (the list box may contain the same path more than once
		//     when "Do not add duplicates" is disabled);
		//   - check physical existence with FileExistsSafe (long-path-safe,
		//     trailing-space/dot-safe, never throws);
		//   - record skipped files so the user can see what was filtered out.
		List<String^>^ decodeFiles = gcnew List<String^>();
		List<String^>^ skippedFiles = gcnew List<String^>();
		Dictionary<String^, bool>^ seenFiles =
			gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);

		for each (String ^ filePath in lstFiles->Items) {
			if (seenFiles->ContainsKey(filePath)) {
				continue;
			}
			seenFiles->Add(filePath, true);

			String^ fileExt = TagReader::GetExtensionSafe(filePath);

			bool isDecodable =
				(fileExt == ".flac" || fileExt == ".oga" || fileExt == ".ogg");

			if (!isDecodable) {
				skippedFiles->Add(filePath);
				continue;
			}

			if (!TagReader::FileExistsSafe(filePath)) {
				skippedFiles->Add(filePath);
				continue;
			}

			decodeFiles->Add(filePath);
		}

		if (decodeFiles->Count == 0) {
			System::Text::StringBuilder^ emptyMsg = gcnew System::Text::StringBuilder();
			emptyMsg->AppendLine("No files to decode.");
			emptyMsg->AppendLine();
			emptyMsg->AppendLine("Only compressed formats can be decoded (.flac, .oga, .ogg).");
			emptyMsg->AppendLine("Uncompressed files (.wav, .aif/.aiff, .w64, .raw) cannot be decoded.");
			if (skippedFiles->Count > 0) {
				emptyMsg->AppendLine();
				emptyMsg->AppendFormat("{0} file(s) were skipped:\r\n", skippedFiles->Count);
				int show = Math::Min(skippedFiles->Count, 10);
				for (int i = 0; i < show; i++) {
					emptyMsg->AppendFormat("  {0}\r\n", skippedFiles[i]);
				}
				if (skippedFiles->Count > 10) {
					emptyMsg->AppendFormat("  ... and {0} more\r\n", skippedFiles->Count - 10);
				}
			}
			MessageBox::Show(
				emptyMsg->ToString(),
				"Nothing to decode",
				MessageBoxButtons::OK,
				MessageBoxIcon::Information);
			return;
		}

		if (skippedFiles->Count > 0) {
			System::Text::StringBuilder^ skipMsg = gcnew System::Text::StringBuilder();
			skipMsg->AppendFormat(
				"{0} file(s) will be skipped (not decodable or missing):\r\n\r\n",
				skippedFiles->Count);
			int show = Math::Min(skippedFiles->Count, 10);
			for (int i = 0; i < show; i++) {
				skipMsg->AppendFormat("  {0}\r\n", skippedFiles[i]);
			}
			if (skippedFiles->Count > 10) {
				skipMsg->AppendFormat("  ... and {0} more\r\n", skippedFiles->Count - 10);
			}
			skipMsg->AppendLine();
			skipMsg->AppendLine("Click OK to continue with the remaining files, or Cancel to abort.");

			System::Windows::Forms::DialogResult skipResult = MessageBox::Show(
				skipMsg->ToString(),
				"Some files will be skipped",
				MessageBoxButtons::OKCancel,
				MessageBoxIcon::Warning);
			if (skipResult != System::Windows::Forms::DialogResult::OK) {
				return;
			}
		}

		// === 5. Precompute output paths and detect conflicts ===
		//
		// The conflict key is the PreparePathForIo-normalized output path:
		//   - adds "\\?\" prefix (so long paths work),
		//   - keeps trailing spaces and dots (so "1.wav " and "1.wav" are
		//     different keys unless they refer to the same physical file after
		//     Win32 path parsing).
		// The dictionary itself is OrdinalIgnoreCase, so "1.FLAC" and "1.flac"
		// collide — which is what we want on Windows.
		//
		// The check runs regardless of output directory and regardless of
		// ReplayGain. Two cases that silently overwrite each other:
		//   - different source formats that map to the same target extension
		//     ("1.flac" and "1.ogg" both become "1.wav" when decoding);
		//   - different folders that map to the same output file name when
		//     the user picks a shared output directory.
		Dictionary<String^, String^>^ outputPaths =
			gcnew Dictionary<String^, String^>();
		Dictionary<String^, List<String^>^>^ pathConflicts =
			gcnew Dictionary<String^, List<String^>^>(StringComparer::OrdinalIgnoreCase);

		for each (String ^ filePath in decodeFiles) {
			String^ outputPath;
			if (isCustomOutputDir) {
				String^ fileName = Path::GetFileName(filePath);
				outputPath = Path::Combine(txtOutputDirectory->Text, Path::ChangeExtension(fileName, ext));
			}
			else {
				outputPath = Path::ChangeExtension(filePath, ext);
			}
			outputPaths[filePath] = outputPath;

			String^ conflictKey = TagReader::PreparePathForIo(outputPath);

			if (!pathConflicts->ContainsKey(conflictKey)) {
				pathConflicts->Add(conflictKey, gcnew List<String^>());
			}
			pathConflicts[conflictKey]->Add(filePath);
		}

		// === 6. Report file-name conflicts ===
		bool hasConflicts = false;
		System::Text::StringBuilder^ conflictList = gcnew System::Text::StringBuilder();

		for each (KeyValuePair<String^, List<String^>^> entry in pathConflicts) {
			if (entry.Value->Count > 1) {
				hasConflicts = true;
				conflictList->AppendFormat("  {0}\r\n", entry.Key);
				for each (String ^ f in entry.Value) {
					conflictList->AppendFormat("    <- {0}\r\n", f);
				}
			}
		}

		if (hasConflicts) {
			System::Windows::Forms::DialogResult dialogResult = MessageBox::Show(
				"File name conflicts detected:\r\n\r\n" +
				conflictList->ToString() +
				"\r\nThese files map to the same output name and would overwrite each other.\r\n"
				"Only the last processed file of each group would remain.\r\n\r\n"
				"Click YES to continue and overwrite the earlier files.\r\n"
				"Click NO to cancel the operation and fix the conflicts manually.",
				"File name conflicts detected",
				MessageBoxButtons::YesNo,
				MessageBoxIcon::Warning);

			if (dialogResult != System::Windows::Forms::DialogResult::Yes) {
				return;
			}
		}

		// === 7. Strip read-only attributes (pre-flight) ===
		//
		// Same logic as in btnEncode_Click: clear the read-only bit when the
		// corresponding preference is enabled, regardless of -f or
		// --delete-input-file.
		{
			bool dontPreserve = this->PreferencesDialog->checkBoxDontPreserveTimestampsPermissions->Checked;
			bool stripInput = dontPreserve && this->PreferencesDialog->checkBoxStripReadOnlyInput->Checked;
			bool stripOutput = dontPreserve && this->PreferencesDialog->checkBoxStripReadOnlyOutput->Checked;

			if (stripInput || stripOutput) {
				for each (String ^ filePath in decodeFiles) {
					if (stripInput) {
						TagReader::TryClearReadOnlyAttribute(filePath);
					}
					if (stripOutput) {
						String^ outPath = outputPaths[filePath];
						if (TagReader::FileExistsSafe(outPath)) {
							TagReader::TryClearReadOnlyAttribute(outPath);
						}
					}
				}
			}
		}

		// === 8. Console ===
		FreeConsole();
		AllocConsole();
		SetConsoleScreenBufferSize(GetStdHandle(STD_OUTPUT_HANDLE), consoleSize);
		StreamWriter^ standardOutput = gcnew StreamWriter(System::Console::OpenStandardOutput());
		standardOutput->AutoFlush = true;
		System::Console::SetOut(standardOutput);
		System::Console::SetError(standardOutput);

		// === 9. Decode ===
		if (isCustomOutputDir) {
			// Custom output directory - decode one by one with -o.
			for each (String ^ filePath in decodeFiles) {
				String^ outputPath = outputPaths[filePath];

				Process^ p = gcnew Process();
				p->StartInfo->FileName = command;
				p->StartInfo->Arguments = args + "-o \"" + outputPath + "\" \"" + filePath + "\"";
				p->StartInfo->UseShellExecute = false;
				p->Start();
				try {
					p->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				p->WaitForExit();
				delete p;
			}
		}
		else {
			// Same output directory - decode in dynamic batches based on the
			// command-line length limit.
			String^ currentBatchArgs = args;
			for each (String ^ filePath in decodeFiles) {
				String^ fileArg = "\"" + filePath + "\" ";
				if (flacExePrefixLen + currentBatchArgs->Length + fileArg->Length > MAX_CMD_LENGTH) {
					Process^ p = gcnew Process();
					p->StartInfo->FileName = command;
					p->StartInfo->Arguments = currentBatchArgs;
					p->StartInfo->UseShellExecute = false;
					p->Start();
					try {
						p->PriorityClass = GetSelectedPriority();
					}
					catch (Exception^) {
					}
					p->WaitForExit();
					delete p;
					currentBatchArgs = args;
				}
				currentBatchArgs += fileArg;
			}
			if (currentBatchArgs != args) {
				Process^ p = gcnew Process();
				p->StartInfo->FileName = command;
				p->StartInfo->Arguments = currentBatchArgs;
				p->StartInfo->UseShellExecute = false;
				p->Start();
				try {
					p->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				p->WaitForExit();
				delete p;
			}
		}

		// === 10. Pause and close console ===
		Process^ pPause = gcnew Process();
		pPause->StartInfo->FileName = "cmd";
		pPause->StartInfo->Arguments = "/c PAUSE";
		pPause->StartInfo->UseShellExecute = false;
		pPause->Start();
		pPause->WaitForExit();
		delete pPause;
		FreeConsole();
	}
	private: System::Void btnTest_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// === 1. Early exit checks ===
		int numberOfFiles = lstFiles->Items->Count;
		if (numberOfFiles == 0) {
			return;
		}

		// === 2. Tool paths and constants ===
		String^ command = "tools/flac.exe";
		String^ args = "-t ";
		COORD consoleSize = { 80, 8000 };
		const int MAX_CMD_LENGTH = 32500; // Real CreateProcess limit is 32767; 32500 leaves headroom.

		String^ flacExePath = Path::GetFullPath("tools/flac.exe");
		int flacExePrefixLen = flacExePath->Length + 3;

		// === 3. Build command-line arguments ===
		if (chkDecodeThroughErrors->Checked == true) args += "-F ";

		// === 4. Console ===
		FreeConsole();
		AllocConsole();
		SetConsoleScreenBufferSize(GetStdHandle(STD_OUTPUT_HANDLE), consoleSize);
		StreamWriter^ standardOutput = gcnew StreamWriter(System::Console::OpenStandardOutput());
		standardOutput->AutoFlush = true;
		System::Console::SetOut(standardOutput);
		System::Console::SetError(standardOutput);

		// === 5. Test files in dynamic batches based on the command-line length limit ===
		String^ currentBatchArgs = args;

		// Deduplicate the list the same way btnEncode_Click and
		// btnDecode_Click do. When "Do not add duplicates" is disabled the
		// same path can appear several times, and without dedup each copy
		// gets tested (or fingerprinted) again, doubling the work.
		Dictionary<String^, bool>^ seenFiles =
			gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);

		for each (String ^ filePath in lstFiles->Items) {
			if (seenFiles->ContainsKey(filePath)) {
				continue;
			}
			seenFiles->Add(filePath, true);
			String^ fileArg = "\"" + filePath + "\" ";
			if (flacExePrefixLen + currentBatchArgs->Length + fileArg->Length > MAX_CMD_LENGTH) {
				Process^ p = gcnew Process();
				p->StartInfo->FileName = command;
				p->StartInfo->Arguments = currentBatchArgs;
				p->StartInfo->UseShellExecute = false;
				p->Start();
				try {
					p->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				p->WaitForExit();
				delete p;
				currentBatchArgs = args;
			}
			currentBatchArgs += fileArg;
		}
		if (currentBatchArgs != args) {
			Process^ p = gcnew Process();
			p->StartInfo->FileName = command;
			p->StartInfo->Arguments = currentBatchArgs;
			p->StartInfo->UseShellExecute = false;
			p->Start();
			try {
				p->PriorityClass = GetSelectedPriority();
			}
			catch (Exception^) {
			}
			p->WaitForExit();
			delete p;
		}

		// === 6. Pause and close console ===
		Process^ pPause = gcnew Process();
		pPause->StartInfo->FileName = "cmd";
		pPause->StartInfo->Arguments = "/c PAUSE";
		pPause->StartInfo->UseShellExecute = false;
		pPause->Start();
		pPause->WaitForExit();
		delete pPause;
		FreeConsole();
	}
	private: System::Void btnFingerprint_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// === 1. Early exit checks ===
		int numberOfFiles = lstFiles->Items->Count;
		if (numberOfFiles == 0) {
			return;
		}

		// === 2. Tool paths and constants ===
		String^ command = "tools/metaflac.exe";
		String^ args = "--show-md5sum ";
		COORD consoleSize = { 80, 8000 };
		const int MAX_CMD_LENGTH = 32500; // Real CreateProcess limit is 32767; 32500 leaves headroom.

		String^ metaflacExePath = Path::GetFullPath("tools/metaflac.exe");
		int metaflacExePrefixLen = metaflacExePath->Length + 3;

		// === 3. Console ===
		FreeConsole();
		AllocConsole();
		SetConsoleScreenBufferSize(GetStdHandle(STD_OUTPUT_HANDLE), consoleSize);
		StreamWriter^ standardOutput = gcnew StreamWriter(System::Console::OpenStandardOutput());
		standardOutput->AutoFlush = true;
		System::Console::SetOut(standardOutput);
		System::Console::SetError(standardOutput);

		// === 4. Show MD5 sums in dynamic batches based on the command-line length limit ===
		String^ currentBatchArgs = args;

		// Deduplicate the list the same way btnEncode_Click,
		// btnDecode_Click and btnTest_Click do. When "Do not add duplicates"
		// is disabled the same path can appear several times, and without
		// dedup each copy gets fingerprinted again, doubling the work.
		Dictionary<String^, bool>^ seenFiles =
			gcnew Dictionary<String^, bool>(StringComparer::OrdinalIgnoreCase);

		for each (String ^ filePath in lstFiles->Items) {
			if (seenFiles->ContainsKey(filePath)) {
				continue;
			}
			seenFiles->Add(filePath, true);
			String^ fileArg = "\"" + filePath + "\" ";
			if (metaflacExePrefixLen + currentBatchArgs->Length + fileArg->Length > MAX_CMD_LENGTH) {
				Process^ p = gcnew Process();
				p->StartInfo->FileName = command;
				p->StartInfo->Arguments = currentBatchArgs;
				p->StartInfo->UseShellExecute = false;
				p->Start();
				try {
					p->PriorityClass = GetSelectedPriority();
				}
				catch (Exception^) {
				}
				p->WaitForExit();
				delete p;
				currentBatchArgs = args;
			}
			currentBatchArgs += fileArg;
		}
		if (currentBatchArgs != args) {
			Process^ p = gcnew Process();
			p->StartInfo->FileName = command;
			p->StartInfo->Arguments = currentBatchArgs;
			p->StartInfo->UseShellExecute = false;
			p->Start();
			try {
				p->PriorityClass = GetSelectedPriority();
			}
			catch (Exception^) {
			}
			p->WaitForExit();
			delete p;
		}

		// === 5. Pause and close console ===
		Process^ pPause = gcnew Process();
		pPause->StartInfo->FileName = "cmd";
		pPause->StartInfo->Arguments = "/c PAUSE";
		pPause->StartInfo->UseShellExecute = false;
		pPause->Start();
		pPause->WaitForExit();
		delete pPause;
		FreeConsole();
	}
	private: System::Void btnExit_Click(System::Object^ sender, System::EventArgs^ e) {
		this->Close();
	}

		   // ----------------------------//
		   // --- Drag and drop stuff --- //
		   // ----------------------------//

	private: System::Void lstFiles_DragEnter(System::Object^ sender, System::Windows::Forms::DragEventArgs^ e) {
		if (!e->Data->GetDataPresent(DataFormats::FileDrop) &&
			!e->Data->GetDataPresent("Shell IDList Array"))
		{
			e->Effect = DragDropEffects::None;
			return;
		}

		// Pick an effect that the drag source actually allows.
		// CD/DVD sources only allow Copy; HDD sources allow Copy/Move/Link.
		if ((e->AllowedEffect & DragDropEffects::Copy) == DragDropEffects::Copy)
			e->Effect = DragDropEffects::Copy;
		else if ((e->AllowedEffect & DragDropEffects::Link) == DragDropEffects::Link)
			e->Effect = DragDropEffects::Link;
		else if ((e->AllowedEffect & DragDropEffects::Move) == DragDropEffects::Move)
			e->Effect = DragDropEffects::Move;
		else
			e->Effect = DragDropEffects::None;
	}
	private: System::Void lstFiles_DragDrop(System::Object^ sender, System::Windows::Forms::DragEventArgs^ e) {
		// Primary source: CF_HDROP (plain file paths).
		array<String^>^ FileDropList = nullptr;
		if (e->Data->GetDataPresent(DataFormats::FileDrop)) {
			FileDropList = dynamic_cast<array<String^>^>(e->Data->GetData(DataFormats::FileDrop));
		}
		// Fallback: on Windows XP the shell fails to render CF_HDROP when the full
		// path exceeds MAX_PATH (260 chars). The PIDL-based CFSTR_SHELLIDLIST is
		// still offered and is not subject to that limit, so recover the paths from it.
		if (FileDropList == nullptr || FileDropList->Length == 0) {
			if (e->Data->GetDataPresent("Shell IDList Array")) {
				FileDropList = ExtractPathsFromShellIdList(e->Data)->ToArray();
			}
		}
		if (FileDropList == nullptr || FileDropList->Length == 0) return;

		List<String^>^ skippedByPermissions = gcnew List<String^>();
		List<String^>^ skippedByOther = gcnew List<String^>();
		int addedCount = 0;
		this->Cursor = Cursors::WaitCursor;
		try
		{
			for each (String ^ FileDropItem in FileDropList) {
				// Directory check WITHOUT BCL normalization: a raw
				// Directory::Exists returns false for folders whose
				// PARENT contains a trailing space/dot (Win32 strips
				// it, the folder is reported as nonexistent) and the
				// drop silently produced an empty list.
				// NOTE: 8.3 short paths are accepted here as well; the
				// short-to-long resolution happens inside TryAddFileToList.
				if (TagReader::DirectoryExistsSafe(FileDropItem)) {
					// Win32-based recursive walk: handles long
					// paths and trailing spaces/dots in ANY
					// component; unreadable folders are recorded,
					// the walk never aborts.
					List<String^>^ foundFiles = gcnew List<String^>();
					TagReader::CollectFilesRecursive(
						FileDropItem, foundFiles,
						skippedByPermissions, skippedByOther);
					for each (String ^ f in foundFiles) {
						// One problematic file must never abort the whole
						// drop: skip it and continue with the rest.
						try {
							if (TryAddFileToList(f)) addedCount++;
						}
						catch (Exception^) {
							// ignore this file
						}
					}
				}
				else {
					// File (or nonexistent item): extension and duplicate checks apply.
					// One problematic file must never abort the whole drop.
					try {
						if (TryAddFileToList(FileDropItem)) addedCount++;
					}
					catch (Exception^) {
						// ignore this file
					}
				}
			}
		}
		finally {
			this->Cursor = Cursors::Default;
		}

		int totalSkipped = skippedByPermissions->Count + skippedByOther->Count;
		if (totalSkipped > 0) {
			StringBuilder^ msg = gcnew StringBuilder();
			if (skippedByPermissions->Count > 0) {
				msg->AppendFormat(
					"{0} folder(s) could not be accessed due to permissions:\r\n",
					skippedByPermissions->Count);
				int show = Math::Min(skippedByPermissions->Count, 10);
				for (int i = 0; i < show; i++) {
					msg->AppendFormat("  {0}\r\n", skippedByPermissions[i]);
				}
				if (skippedByPermissions->Count > 10) {
					msg->AppendFormat("  ... and {0} more\r\n", skippedByPermissions->Count - 10);
				}
				msg->AppendLine();
			}
			if (skippedByOther->Count > 0) {
				msg->AppendFormat(
					"{0} folder(s) could not be read (I/O or path error):\r\n",
					skippedByOther->Count);
				int show = Math::Min(skippedByOther->Count, 10);
				for (int i = 0; i < show; i++) {
					msg->AppendFormat("  {0}\r\n", skippedByOther[i]);
				}
				if (skippedByOther->Count > 10) {
					msg->AppendFormat("  ... and {0} more\r\n", skippedByOther->Count - 10);
				}
				msg->AppendLine();
			}
			msg->Append("Files inside those folders were not added.");
			MessageBox::Show(
				msg->ToString(),
				"Some folders were skipped",
				MessageBoxButtons::OK,
				MessageBoxIcon::Warning
			);
		}
	}
	private: List<String^>^ ExtractPathsFromShellIdList(System::Windows::Forms::IDataObject^ data) {
		List<String^>^ paths = gcnew List<String^>();
		// Retrieve the raw CFSTR_SHELLIDLIST blob. Depending on how the shell rendered it,
		// GetData returns either a MemoryStream or a byte array.
		Object^ obj = data->GetData(L"Shell IDList Array");
		array<Byte>^ bytes = nullptr;
		Stream^ stream = dynamic_cast<Stream^>(obj);
		if (stream != nullptr) {
			// Shell may return a stream with Position != 0.
			// We must seek to the beginning before reading.
			if (stream->CanSeek) {
				stream->Position = 0;
			}
			bytes = gcnew array<Byte>((int)stream->Length);

			// Stream::Read may legitimately return fewer bytes than requested
			// Fill in a loop until the buffer is complete or the stream
			// reports EOF. A short read leaves zeros in the tail; the CIDA bound
			// checks below (cidl and aoffset against the blob length) then
			// reject the truncated blob instead of parsing garbage.
			for (int filled = 0; filled < bytes->Length; ) {
				int n = stream->Read(bytes, filled, bytes->Length - filled);
				if (n <= 0) break;
				filled += n;
			}
		}
		else {
			bytes = dynamic_cast<array<Byte>^>(obj);
		}
		if (bytes == nullptr || bytes->Length < 8) return paths;
		// Pin the managed buffer so the native PIDL pointers below stay valid.
		cli::pin_ptr<Byte> pinned = &bytes[0];
		Byte* pRaw = pinned;
		const BYTE* pBase = pRaw;
		// CIDA layout: UINT cidl, then UINT aoffset[cidl + 1].
		UINT cidl = *(const UINT*)pBase;
		if (cidl == 0) return paths;
		// Bound cidl BEFORE any multiplication. On a 32-bit target
		// (cidl + 1) * sizeof(UINT) can wrap around to a small value,
		// which would defeat the size check and let us read aoffset[]
		// past the end of the managed array.
		// Required: sizeof(UINT) + (cidl + 1) * sizeof(UINT) <= bytes->Length
		// Rewritten without overflow as: cidl < maxOffsets.
		size_t maxOffsets = ((size_t)bytes->Length - sizeof(UINT)) / sizeof(UINT);
		if ((size_t)cidl >= maxOffsets) return paths;
		// Now the multiplication is guaranteed to fit and not to overflow.
		size_t headerSize = sizeof(UINT) + ((size_t)cidl + 1) * sizeof(UINT);
		const UINT* aoffset = (const UINT*)(pBase + sizeof(UINT));
		// aoffset[0] -> absolute PIDL of the parent folder.
		// Guard every offset: must be within bounds AND point past the CIDA header.
		if ((size_t)aoffset[0] < headerSize || (size_t)aoffset[0] >= (size_t)bytes->Length) {
			return paths;
		}
		LPCITEMIDLIST parentPidl = (LPCITEMIDLIST)(pBase + aoffset[0]);
		String^ parentPath = nullptr;
		IShellFolder* pDesktop = NULL;
		IShellFolder* pParentFolder = NULL;
		if (SUCCEEDED(SHGetDesktopFolder(&pDesktop))) {
			// The try/finally must wrap everything after acquiring pDesktop,
			// not just the child iteration loop. Otherwise, an OutOfMemoryException
			// during the parentPath fallback allocation would leak pDesktop.
			try {
				// 1. Try the standard MAX_PATH way first.
				WCHAR parentBuf[MAX_PATH];
				if (SHGetPathFromIDListW(parentPidl, parentBuf)) {
					parentPath = gcnew String(parentBuf);
				}
				else {
					// Fallback for long parent paths on Windows XP.
					//
					// STRRET is decoded MANUALLY instead of calling StrRetToBufW:
					// StrRetToBuf may take ownership of STRRET_WSTR::pOleStr and
					// free it internally, so freeing it again here would be a
					// double free (heap corruption). Handling all three STRRET
					// forms ourselves makes ownership explicit: only WSTR owns
					// memory, and we free it exactly once.
					STRRET strret;
					ZeroMemory(&strret, sizeof(strret));
					if (SUCCEEDED(pDesktop->GetDisplayNameOf(parentPidl, SHGDN_FORPARSING, &strret))) {
						try {
							if (strret.uType == STRRET_WSTR) {
								if (strret.pOleStr != NULL) {
									parentPath = gcnew String(strret.pOleStr);
								}
							}
							else if (strret.uType == STRRET_CSTR) {
								// Inline ANSI buffer, owned by the struct: nothing to free.
								parentPath = System::Runtime::InteropServices::Marshal::PtrToStringAnsi(
									System::IntPtr((void*)strret.cStr));
							}
							else if (strret.uType == STRRET_OFFSET) {
								// ANSI string stored inside the SHITEMID itself.
								// The offset must stay inside the first item id.
								if (strret.uOffset > 0 && strret.uOffset < parentPidl->mkid.cb) {
									parentPath = System::Runtime::InteropServices::Marshal::PtrToStringAnsi(
										System::IntPtr((void*)((char*)parentPidl + strret.uOffset)));
								}
							}
						}
						finally {
							if (strret.uType == STRRET_WSTR && strret.pOleStr != NULL) {
								CoTaskMemFree(strret.pOleStr);
								strret.pOleStr = NULL;
							}
						}
					}
				}
				// 2. Bind to the parent folder and iterate children.
				if (SUCCEEDED(pDesktop->BindToObject(parentPidl, NULL, __uuidof(IShellFolder), (void**)&pParentFolder))) {
					for (UINT i = 1; i <= cidl; i++) {
						// Also check against headerSize to prevent pointing into the
						// CIDA header itself (protection against malformed CIDA).
						if ((size_t)aoffset[i] < headerSize || (size_t)aoffset[i] >= (size_t)bytes->Length) {
							continue;
						}
						LPCITEMIDLIST childPidl = (LPCITEMIDLIST)(pBase + aoffset[i]);
						STRRET strret;
						ZeroMemory(&strret, sizeof(strret));
						if (SUCCEEDED(pParentFolder->GetDisplayNameOf(childPidl, SHGDN_INFOLDER | SHGDN_FORPARSING, &strret))) {
							String^ name = nullptr;
							// Same manual STRRET decoding as for the parent folder:
							// single owner of pOleStr, single CoTaskMemFree.
							try {
								if (strret.uType == STRRET_WSTR) {
									if (strret.pOleStr != NULL) {
										name = gcnew String(strret.pOleStr);
									}
								}
								else if (strret.uType == STRRET_CSTR) {
									name = System::Runtime::InteropServices::Marshal::PtrToStringAnsi(
										System::IntPtr((void*)strret.cStr));
								}
								else if (strret.uType == STRRET_OFFSET) {
									if (strret.uOffset > 0 && strret.uOffset < childPidl->mkid.cb) {
										name = System::Runtime::InteropServices::Marshal::PtrToStringAnsi(
											System::IntPtr((void*)((char*)childPidl + strret.uOffset)));
									}
								}
							}
							finally {
								if (strret.uType == STRRET_WSTR && strret.pOleStr != NULL) {
									CoTaskMemFree(strret.pOleStr);
									strret.pOleStr = NULL;
								}
							}
							if (String::IsNullOrEmpty(name)) {
								continue;
							}
							String^ fullPath = nullptr;
							if (name->IndexOf(L'\\') >= 0 || name->IndexOf(L':') >= 0) {
								// Already returned as a full path.
								fullPath = name;
							}
							else if (parentPath != nullptr) {
								// Bare file name: combine with the parent folder path.
								// Account for a trailing backslash (e.g., CD-ROM root "D:\").
								String^ sep = parentPath->EndsWith(L"\\") ? L"" : L"\\";
								fullPath = parentPath + sep + name;
							}
							if (fullPath != nullptr) {
								paths->Add(fullPath);
							}
						}
					}
				}
			}
			finally {
				// Guaranteed cleanup of COM interfaces regardless of where an exception occurred.
				if (pParentFolder != NULL) {
					pParentFolder->Release();
				}
				pDesktop->Release();
			}
		}
		return paths;
	}

	private: System::Void Form1_Load(System::Object^ sender, System::EventArgs^ e) {
		Environment::CurrentDirectory = Application::StartupPath;
		LoadSettings("settings.txt");

		checkBoxOptionMT_CheckedChanged(checkBoxOptionMT, nullptr);
		checkBoxAddPrefix_CheckedChanged(checkBoxAddPrefix, nullptr);
		checkBoxOptionR_CheckedChanged(checkBoxOptionR, nullptr);
		checkCommandLine_CheckedChanged(checkCommandLine, nullptr);
		checkCuesheet_CheckedChanged(checkCuesheet, nullptr);
		chkReplayGain_CheckStateChanged(chkReplayGain, nullptr);

		// High-DPI guard: at a large DPI scale the auto-scaled form becomes
		// taller than the screen, and the bottom row of buttons is cut off.
		// Clamp the window to the screen working area and make it resizable
		// so the user can enlarge it and get rid of the scrollbars.
		System::Drawing::Rectangle workingArea = Screen::GetWorkingArea(this);
		if (this->Width > workingArea.Width || this->Height > workingArea.Height) {
			int newWidth = this->Width;
			int newHeight = this->Height;
			if (this->Height > workingArea.Height) {
				// The window is too tall: it will be clipped to the working
				// area and a vertical scrollbar will appear. That scrollbar
				// steals width from the client area, which in turn makes the
				// content spill horizontally and triggers a second,
				// horizontal scrollbar. Widen the window by the scrollbar
				// width so the content still fits and the horizontal bar
				// does not appear.
				newHeight = workingArea.Height;
				newWidth = Math::Min(this->Width + SystemInformation::VerticalScrollBarWidth, workingArea.Width);
			}
			if (newWidth > workingArea.Width) {
				newWidth = workingArea.Width;
			}
			this->Size = System::Drawing::Size(newWidth, newHeight);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::Sizable;
			this->MaximizeBox = true;
		}
	}
	private: System::Void Form1_Shown(System::Object^ sender, System::EventArgs^ e) {
		this->PreferencesDialog->checkBoxCheckForUpdatesOnStartup->CheckedChanged += gcnew System::EventHandler(this, &FLACfrontend::Form1::checkBoxCheckForUpdatesOnStartup_CheckedChanged);

		if (this->PreferencesDialog->checkBoxCheckForUpdatesOnStartup->Checked) {
			CheckForUpdate(false);
		}

		if (!(File::Exists("tools/flac.exe"))) {
			MessageBox::Show(this, "flac.exe is not found, FLAC Frontend-H can't be used without it. Please reinstall FLAC frontend", "FLAC not found", MessageBoxButtons::OK, MessageBoxIcon::Error);
			// exit(1);
		}
		if (!(File::Exists("tools/metaflac.exe"))) {
			MessageBox::Show(this, "metaflac.exe is not found, FLAC Frontend-H can't be used without it. Please reinstall FLAC frontend", "metaflac not found", MessageBoxButtons::OK, MessageBoxIcon::Error);
			// exit(1);
		}
	}
	private: System::Void Form1_FormClosing(System::Object^ sender, System::Windows::Forms::FormClosingEventArgs^ e) {
		SaveSettings("settings.txt"); // Save settings on close
	}

	private: System::Void checkBoxOptionP_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxOptionE_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxOptionMT_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		if (checkBoxOptionMT->Checked)
		{
			textBoxMT->Enabled = true;
		}
		else
		{
			textBoxMT->Enabled = false;
		}
	}
	private: System::Void textBoxMT_KeyPress(System::Object^ sender, System::Windows::Forms::KeyPressEventArgs^ e)
	{
		// Allow only digits and control characters (Backspace, etc.)
		if (!Char::IsDigit(e->KeyChar) && !Char::IsControl(e->KeyChar))
		{
			e->Handled = true;
		}
	}
	private: System::Void textBoxMT_Validating(System::Object^ sender, System::ComponentModel::CancelEventArgs^ e)
	{
		// Only validate when the checkbox is enabled (otherwise the value is ignored anyway)
		if (!checkBoxOptionMT->Checked) return;

		String^ text = textBoxMT->Text->Trim();
		int threads = 0;

		// Empty or non-numeric: reset to default
		if (String::IsNullOrEmpty(text) || !Int32::TryParse(text, threads))
		{
			textBoxMT->Text = L"1";
			return;
		}

		// Clamp to 0
		if (threads < 0)
		{
			textBoxMT->Text = L"0";
		}
	}
	private: System::Void textBoxMT_TextChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxAddPrefix_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		if (checkBoxAddPrefix->Checked)
		{
			textBoxPrefixUser->Enabled = true;
		}
		else
		{
			textBoxPrefixUser->Enabled = false;
		}
	}
	private: System::Void textBoxPrefixUser_TextChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxOverwrite_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxOptionR_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		if (checkBoxOptionR->Checked)
		{
			textBoxR->Enabled = true;
			trackBarR->Enabled = true;
		}
		else
		{
			textBoxR->Enabled = false;
			trackBarR->Enabled = false;
		}
	}
	private: System::Void checkBoxNoPadding_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxExactRice_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void checkBoxRiceParameterSearch_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
	}
	private: System::Void comboBoxCommandLine_TextChanged(System::Object^ sender, System::EventArgs^ e) {
		if (PreferencesDialog->checkBoxSaveCommandLineHistory->Checked && String::IsNullOrWhiteSpace(comboBoxCommandLine->Text)) {
			if (comboBoxCommandLine->Items->Contains("")) {
				comboBoxCommandLine->Items->Remove("");
			}
		}
	}
	private: System::Void numericUpDownCommandLineHistoryLimit_ValueChanged(System::Object^ sender, System::EventArgs^ e) {
		if (PreferencesDialog->checkBoxSaveCommandLineHistory->Checked) {
			while (comboBoxCommandLine->Items->Count > PreferencesDialog->numericUpDownCommandLineHistoryLimit->Value) {
				comboBoxCommandLine->Items->RemoveAt(comboBoxCommandLine->Items->Count - 1);
			}
		}
	}
	private: System::Void checkBoxCheckForUpdatesOnStartup_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		if (this->PreferencesDialog->checkBoxCheckForUpdatesOnStartup->Checked) {
			CheckForUpdate(true);
		}
		else {
			ignoredVersion = nullptr;
			SaveSettings("settings.txt");
		}
	}
	private: System::Void checkBoxSaveCommandLineHistory_CheckedChanged(System::Object^ sender, System::EventArgs^ e) {
		if (!PreferencesDialog->checkBoxSaveCommandLineHistory->Checked) {
			comboBoxCommandLine->Items->Clear();
		}
	}
	private: System::Void comboBoxCommandLine_Validated(System::Object^ sender, System::EventArgs^ e) {
		comboBoxCommandLine->SelectionStart = comboBoxCommandLine->Text->Length;
		comboBoxCommandLine->SelectionLength = 0;
	}
	private: System::Void comboBoxCommandLine_Leave(System::Object^ sender, System::EventArgs^ e) {
		if (PreferencesDialog->checkBoxSaveCommandLineHistory->Checked &&
			!String::IsNullOrWhiteSpace(comboBoxCommandLine->Text)) {

			if (!comboBoxCommandLine->Items->Contains(comboBoxCommandLine->Text)) {
				comboBoxCommandLine->Items->Insert(0, comboBoxCommandLine->Text);
			}
			while (comboBoxCommandLine->Items->Count > PreferencesDialog->numericUpDownCommandLineHistoryLimit->Value) {
				comboBoxCommandLine->Items->RemoveAt(comboBoxCommandLine->Items->Count - 1);
			}
		}
	}
	private: System::Void comboBoxCommandLine_KeyDown(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e) {
		if (e->KeyCode == Keys::Enter) {
			comboBoxCommandLine_Leave(sender, e);
			e->Handled = true;
			e->SuppressKeyPress = true;
		}
	}
	private: System::Void Preferences_ShowViewTagsButtonChanged(System::Object^ sender, System::EventArgs^ e) {
		btnViewTags->Visible = this->PreferencesDialog->checkBoxPreferences_Show_View_Tags_Button->Checked;
	}
	};
}
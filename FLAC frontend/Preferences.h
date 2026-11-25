#pragma once
using namespace System;
using namespace System::ComponentModel;
using namespace System::Windows::Forms;
using namespace System::Drawing;

namespace FLACfrontend {

	/// <summary>
	/// Preferences dialog. The form only edits UI state; Form1 reads/writes settings.txt.
	/// </summary>
	public ref class Preferences : public System::Windows::Forms::Form
	{
	public:

		// =====================================================================
		//  CONSTRUCTOR
		// =====================================================================

		Preferences(void)
		{
			InitializeComponent();

			// Default process priority: Normal (index 2).
			if (this->comboBoxProcessPriority != nullptr)
			{
				this->comboBoxProcessPriority->SelectedIndex = 2;
			}
		}

		// =====================================================================
		//  PUBLIC EVENTS
		// =====================================================================

		// Raised when the "Show 'View Tags' button" checkbox changes.
		event System::EventHandler^ ShowViewTagsButtonChanged;

		// =====================================================================
		//  PUBLIC CONTROLS USED BY FORM1
		// =====================================================================

		System::Windows::Forms::GroupBox^ groupBoxPreferences_General;
		System::Windows::Forms::CheckBox^ checkBoxDoNotAddDuplicatesToList;
		System::Windows::Forms::CheckBox^ checkBoxSaveCommandLineHistory;
		System::Windows::Forms::NumericUpDown^ numericUpDownCommandLineHistoryLimit;
		System::Windows::Forms::CheckBox^ checkBoxCheckForUpdatesOnStartup;

		System::Windows::Forms::GroupBox^ groupBoxPreferences_Processing;
		System::Windows::Forms::ComboBox^ comboBoxProcessPriority;
		System::Windows::Forms::CheckBox^ checkBoxDontPreserveTimestampsPermissions;
		System::Windows::Forms::CheckBox^ checkBoxStripReadOnlyInput;
		System::Windows::Forms::CheckBox^ checkBoxStripReadOnlyOutput;

		System::Windows::Forms::GroupBox^ groupBoxPreferences_Tags;
		System::Windows::Forms::CheckBox^ checkBoxPreferences_Show_View_Tags_Button;
		System::Windows::Forms::CheckBox^ checkBoxPreferences_Show_View_Tags_Window;
		System::Windows::Forms::CheckBox^ checkBoxPreferences_Parallel_Tags_Reading;

	protected:

		// =====================================================================
		//  DESTRUCTOR
		// =====================================================================

		~Preferences()
		{
			if (components)
			{
				delete components;
			}
		}

	private:

		// =====================================================================
		//  PRIVATE CONTROLS AND DESIGNER STATE
		// =====================================================================

		System::Windows::Forms::Button^ buttonOkPreferences;
		System::Windows::Forms::ToolTip^ toolTipPreferences;
		System::Windows::Forms::Label^ labelProcessPriority;
		System::ComponentModel::IContainer^ components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(Preferences::typeid));
			this->checkBoxCheckForUpdatesOnStartup = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxDontPreserveTimestampsPermissions = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxSaveCommandLineHistory = (gcnew System::Windows::Forms::CheckBox());
			this->numericUpDownCommandLineHistoryLimit = (gcnew System::Windows::Forms::NumericUpDown());
			this->checkBoxStripReadOnlyInput = (gcnew System::Windows::Forms::CheckBox());
			this->buttonOkPreferences = (gcnew System::Windows::Forms::Button());
			this->toolTipPreferences = (gcnew System::Windows::Forms::ToolTip(this->components));
			this->checkBoxDoNotAddDuplicatesToList = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxPreferences_Show_View_Tags_Window = (gcnew System::Windows::Forms::CheckBox());
			this->comboBoxProcessPriority = (gcnew System::Windows::Forms::ComboBox());
			this->labelProcessPriority = (gcnew System::Windows::Forms::Label());
			this->checkBoxPreferences_Show_View_Tags_Button = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxPreferences_Parallel_Tags_Reading = (gcnew System::Windows::Forms::CheckBox());
			this->checkBoxStripReadOnlyOutput = (gcnew System::Windows::Forms::CheckBox());
			this->groupBoxPreferences_Tags = (gcnew System::Windows::Forms::GroupBox());
			this->groupBoxPreferences_Processing = (gcnew System::Windows::Forms::GroupBox());
			this->groupBoxPreferences_General = (gcnew System::Windows::Forms::GroupBox());
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numericUpDownCommandLineHistoryLimit))->BeginInit();
			this->groupBoxPreferences_Tags->SuspendLayout();
			this->groupBoxPreferences_Processing->SuspendLayout();
			this->groupBoxPreferences_General->SuspendLayout();
			this->SuspendLayout();
			// 
			// checkBoxCheckForUpdatesOnStartup
			// 
			this->checkBoxCheckForUpdatesOnStartup->AutoSize = true;
			this->checkBoxCheckForUpdatesOnStartup->Location = System::Drawing::Point(13, 65);
			this->checkBoxCheckForUpdatesOnStartup->Name = L"checkBoxCheckForUpdatesOnStartup";
			this->checkBoxCheckForUpdatesOnStartup->Size = System::Drawing::Size(163, 17);
			this->checkBoxCheckForUpdatesOnStartup->TabIndex = 3;
			this->checkBoxCheckForUpdatesOnStartup->Text = L"Check for updates on startup";
			this->toolTipPreferences->SetToolTip(this->checkBoxCheckForUpdatesOnStartup, L"Automatically check for updates at startup.\r\nCheck for updates immediately when r"
				L"e-enabled.\r\n\r\nThis feature might fail on Windows XP due to outdated TLS protocol"
				L"s.");
			this->checkBoxCheckForUpdatesOnStartup->UseVisualStyleBackColor = true;
			// 
			// checkBoxDontPreserveTimestampsPermissions
			// 
			this->checkBoxDontPreserveTimestampsPermissions->AutoSize = true;
			this->checkBoxDontPreserveTimestampsPermissions->Location = System::Drawing::Point(13, 42);
			this->checkBoxDontPreserveTimestampsPermissions->Name = L"checkBoxDontPreserveTimestampsPermissions";
			this->checkBoxDontPreserveTimestampsPermissions->Size = System::Drawing::Size(228, 17);
			this->checkBoxDontPreserveTimestampsPermissions->TabIndex = 2;
			this->checkBoxDontPreserveTimestampsPermissions->Text = L"Don\'t preserve timestamps and permissions";
			this->toolTipPreferences->SetToolTip(this->checkBoxDontPreserveTimestampsPermissions, resources->GetString(L"checkBoxDontPreserveTimestampsPermissions.ToolTip"));
			this->checkBoxDontPreserveTimestampsPermissions->UseVisualStyleBackColor = true;
			this->checkBoxDontPreserveTimestampsPermissions->CheckedChanged += gcnew System::EventHandler(this, &Preferences::checkBoxDontPreserveTimestampsPermissions_CheckedChanged);
			// 
			// checkBoxSaveCommandLineHistory
			// 
			this->checkBoxSaveCommandLineHistory->AutoSize = true;
			this->checkBoxSaveCommandLineHistory->Location = System::Drawing::Point(13, 42);
			this->checkBoxSaveCommandLineHistory->Name = L"checkBoxSaveCommandLineHistory";
			this->checkBoxSaveCommandLineHistory->Size = System::Drawing::Size(182, 17);
			this->checkBoxSaveCommandLineHistory->TabIndex = 1;
			this->checkBoxSaveCommandLineHistory->Text = L"Save command-line history. Limit:";
			this->toolTipPreferences->SetToolTip(this->checkBoxSaveCommandLineHistory, L"Remember the extra command-line options you typed in the\r\nmain window and offer t"
				L"hem as a drop-down list.");
			this->checkBoxSaveCommandLineHistory->UseVisualStyleBackColor = true;
			this->checkBoxSaveCommandLineHistory->CheckedChanged += gcnew System::EventHandler(this, &Preferences::checkBoxSaveCommandLineHistory_CheckedChanged);
			// 
			// numericUpDownCommandLineHistoryLimit
			// 
			this->numericUpDownCommandLineHistoryLimit->Enabled = false;
			this->numericUpDownCommandLineHistoryLimit->Location = System::Drawing::Point(197, 41);
			this->numericUpDownCommandLineHistoryLimit->Maximum = System::Decimal(gcnew cli::array< System::Int32 >(4) { 1000, 0, 0, 0 });
			this->numericUpDownCommandLineHistoryLimit->Minimum = System::Decimal(gcnew cli::array< System::Int32 >(4) { 1, 0, 0, 0 });
			this->numericUpDownCommandLineHistoryLimit->Name = L"numericUpDownCommandLineHistoryLimit";
			this->numericUpDownCommandLineHistoryLimit->Size = System::Drawing::Size(44, 20);
			this->numericUpDownCommandLineHistoryLimit->TabIndex = 2;
			this->toolTipPreferences->SetToolTip(this->numericUpDownCommandLineHistoryLimit, L"Maximum number of remembered command-line entries.\r\nOlder entries are discarded w"
				L"hen the limit is reached.");
			this->numericUpDownCommandLineHistoryLimit->Value = System::Decimal(gcnew cli::array< System::Int32 >(4) { 10, 0, 0, 0 });
			// 
			// checkBoxStripReadOnlyInput
			// 
			this->checkBoxStripReadOnlyInput->AutoSize = true;
			this->checkBoxStripReadOnlyInput->Enabled = false;
			this->checkBoxStripReadOnlyInput->Location = System::Drawing::Point(30, 65);
			this->checkBoxStripReadOnlyInput->Name = L"checkBoxStripReadOnlyInput";
			this->checkBoxStripReadOnlyInput->Size = System::Drawing::Size(214, 17);
			this->checkBoxStripReadOnlyInput->TabIndex = 3;
			this->checkBoxStripReadOnlyInput->Text = L"Try to remove \'read-only\' from intput files";
			this->toolTipPreferences->SetToolTip(this->checkBoxStripReadOnlyInput, resources->GetString(L"checkBoxStripReadOnlyInput.ToolTip"));
			this->checkBoxStripReadOnlyInput->UseVisualStyleBackColor = true;
			// 
			// buttonOkPreferences
			// 
			this->buttonOkPreferences->Anchor = System::Windows::Forms::AnchorStyles::Bottom;
			this->buttonOkPreferences->Location = System::Drawing::Point(105, 326);
			this->buttonOkPreferences->Name = L"buttonOkPreferences";
			this->buttonOkPreferences->Size = System::Drawing::Size(75, 23);
			this->buttonOkPreferences->TabIndex = 3;
			this->buttonOkPreferences->Text = L"OK";
			this->buttonOkPreferences->UseVisualStyleBackColor = true;
			this->buttonOkPreferences->Click += gcnew System::EventHandler(this, &Preferences::buttonOkPreferences_Click);
			// 
			// checkBoxDoNotAddDuplicatesToList
			// 
			this->checkBoxDoNotAddDuplicatesToList->AutoSize = true;
			this->checkBoxDoNotAddDuplicatesToList->Location = System::Drawing::Point(13, 19);
			this->checkBoxDoNotAddDuplicatesToList->Name = L"checkBoxDoNotAddDuplicatesToList";
			this->checkBoxDoNotAddDuplicatesToList->Size = System::Drawing::Size(185, 17);
			this->checkBoxDoNotAddDuplicatesToList->TabIndex = 0;
			this->checkBoxDoNotAddDuplicatesToList->Text = L"Do not add files already in the List";
			this->toolTipPreferences->SetToolTip(this->checkBoxDoNotAddDuplicatesToList, L"If enabled, a file path already present in the list will not be added again.\r\nFil"
				L"es with the same name in different folders are not affected.");
			this->checkBoxDoNotAddDuplicatesToList->UseVisualStyleBackColor = true;
			// 
			// checkBoxPreferences_Show_View_Tags_Window
			// 
			this->checkBoxPreferences_Show_View_Tags_Window->AutoSize = true;
			this->checkBoxPreferences_Show_View_Tags_Window->Location = System::Drawing::Point(13, 42);
			this->checkBoxPreferences_Show_View_Tags_Window->Name = L"checkBoxPreferences_Show_View_Tags_Window";
			this->checkBoxPreferences_Show_View_Tags_Window->Size = System::Drawing::Size(229, 17);
			this->checkBoxPreferences_Show_View_Tags_Window->TabIndex = 1;
			this->checkBoxPreferences_Show_View_Tags_Window->Text = L"Show \'View Tags\' window before encoding";
			this->toolTipPreferences->SetToolTip(this->checkBoxPreferences_Show_View_Tags_Window, L"Show \'View Tags\' window before\r\nencoding with Album ReplayGain by Tags");
			this->checkBoxPreferences_Show_View_Tags_Window->UseVisualStyleBackColor = true;
			// 
			// comboBoxProcessPriority
			// 
			this->comboBoxProcessPriority->DropDownStyle = System::Windows::Forms::ComboBoxStyle::DropDownList;
			this->comboBoxProcessPriority->FormattingEnabled = true;
			this->comboBoxProcessPriority->Items->AddRange(gcnew cli::array< System::Object^  >(5) {
				L"Idle", L"BelowNormal", L"Normal",
					L"AboveNormal", L"High"
			});
			this->comboBoxProcessPriority->Location = System::Drawing::Point(97, 16);
			this->comboBoxProcessPriority->Name = L"comboBoxProcessPriority";
			this->comboBoxProcessPriority->Size = System::Drawing::Size(157, 21);
			this->comboBoxProcessPriority->TabIndex = 1;
			this->toolTipPreferences->SetToolTip(this->comboBoxProcessPriority, resources->GetString(L"comboBoxProcessPriority.ToolTip"));
			// 
			// labelProcessPriority
			// 
			this->labelProcessPriority->AutoSize = true;
			this->labelProcessPriority->Location = System::Drawing::Point(10, 20);
			this->labelProcessPriority->Name = L"labelProcessPriority";
			this->labelProcessPriority->Size = System::Drawing::Size(81, 13);
			this->labelProcessPriority->TabIndex = 0;
			this->labelProcessPriority->Text = L"Process priority:";
			this->toolTipPreferences->SetToolTip(this->labelProcessPriority, resources->GetString(L"labelProcessPriority.ToolTip"));
			// 
			// checkBoxPreferences_Show_View_Tags_Button
			// 
			this->checkBoxPreferences_Show_View_Tags_Button->AutoSize = true;
			this->checkBoxPreferences_Show_View_Tags_Button->Location = System::Drawing::Point(13, 19);
			this->checkBoxPreferences_Show_View_Tags_Button->Name = L"checkBoxPreferences_Show_View_Tags_Button";
			this->checkBoxPreferences_Show_View_Tags_Button->Size = System::Drawing::Size(143, 17);
			this->checkBoxPreferences_Show_View_Tags_Button->TabIndex = 0;
			this->checkBoxPreferences_Show_View_Tags_Button->Text = L"Show \'View Tags\' button";
			this->toolTipPreferences->SetToolTip(this->checkBoxPreferences_Show_View_Tags_Button, L"Show or hide the \'View tags\' button on the main window.\r\nThe button opens a detai"
				L"led tag analysis and album grouping preview for all files in the list.");
			this->checkBoxPreferences_Show_View_Tags_Button->UseVisualStyleBackColor = true;
			this->checkBoxPreferences_Show_View_Tags_Button->CheckedChanged += gcnew System::EventHandler(this, &Preferences::checkBoxPreferences_Show_View_Tags_Button_CheckedChanged);
			// 
			// checkBoxPreferences_Parallel_Tags_Reading
			// 
			this->checkBoxPreferences_Parallel_Tags_Reading->AutoSize = true;
			this->checkBoxPreferences_Parallel_Tags_Reading->Location = System::Drawing::Point(13, 65);
			this->checkBoxPreferences_Parallel_Tags_Reading->Name = L"checkBoxPreferences_Parallel_Tags_Reading";
			this->checkBoxPreferences_Parallel_Tags_Reading->Size = System::Drawing::Size(125, 17);
			this->checkBoxPreferences_Parallel_Tags_Reading->TabIndex = 2;
			this->checkBoxPreferences_Parallel_Tags_Reading->Text = L"Parallel Tags reading";
			this->toolTipPreferences->SetToolTip(this->checkBoxPreferences_Parallel_Tags_Reading, L"Read tags of multiple files simultaneously using the thread pool.\r\n\r\nSpeeds up ta"
				L"g reports and album grouping on multi-core systems,\r\nbut may be slower on a sing"
				L"le-core CPU or a slow HDD.");
			this->checkBoxPreferences_Parallel_Tags_Reading->UseVisualStyleBackColor = true;
			// 
			// checkBoxStripReadOnlyOutput
			// 
			this->checkBoxStripReadOnlyOutput->AutoSize = true;
			this->checkBoxStripReadOnlyOutput->Enabled = false;
			this->checkBoxStripReadOnlyOutput->Location = System::Drawing::Point(30, 88);
			this->checkBoxStripReadOnlyOutput->Name = L"checkBoxStripReadOnlyOutput";
			this->checkBoxStripReadOnlyOutput->Size = System::Drawing::Size(218, 17);
			this->checkBoxStripReadOnlyOutput->TabIndex = 4;
			this->checkBoxStripReadOnlyOutput->Text = L"Try to remove \'read-only\' from output files";
			this->toolTipPreferences->SetToolTip(this->checkBoxStripReadOnlyOutput, resources->GetString(L"checkBoxStripReadOnlyOutput.ToolTip"));
			this->checkBoxStripReadOnlyOutput->UseVisualStyleBackColor = true;
			// 
			// groupBoxPreferences_Tags
			// 
			this->groupBoxPreferences_Tags->Controls->Add(this->checkBoxPreferences_Show_View_Tags_Button);
			this->groupBoxPreferences_Tags->Controls->Add(this->checkBoxPreferences_Show_View_Tags_Window);
			this->groupBoxPreferences_Tags->Controls->Add(this->checkBoxPreferences_Parallel_Tags_Reading);
			this->groupBoxPreferences_Tags->Location = System::Drawing::Point(12, 227);
			this->groupBoxPreferences_Tags->Name = L"groupBoxPreferences_Tags";
			this->groupBoxPreferences_Tags->Size = System::Drawing::Size(260, 90);
			this->groupBoxPreferences_Tags->TabIndex = 2;
			this->groupBoxPreferences_Tags->TabStop = false;
			this->groupBoxPreferences_Tags->Text = L"Tags";
			// 
			// groupBoxPreferences_Processing
			// 
			this->groupBoxPreferences_Processing->Controls->Add(this->labelProcessPriority);
			this->groupBoxPreferences_Processing->Controls->Add(this->comboBoxProcessPriority);
			this->groupBoxPreferences_Processing->Controls->Add(this->checkBoxDontPreserveTimestampsPermissions);
			this->groupBoxPreferences_Processing->Controls->Add(this->checkBoxStripReadOnlyInput);
			this->groupBoxPreferences_Processing->Controls->Add(this->checkBoxStripReadOnlyOutput);
			this->groupBoxPreferences_Processing->Location = System::Drawing::Point(12, 108);
			this->groupBoxPreferences_Processing->Name = L"groupBoxPreferences_Processing";
			this->groupBoxPreferences_Processing->Size = System::Drawing::Size(260, 113);
			this->groupBoxPreferences_Processing->TabIndex = 1;
			this->groupBoxPreferences_Processing->TabStop = false;
			this->groupBoxPreferences_Processing->Text = L"Processing";
			// 
			// groupBoxPreferences_General
			// 
			this->groupBoxPreferences_General->Controls->Add(this->checkBoxDoNotAddDuplicatesToList);
			this->groupBoxPreferences_General->Controls->Add(this->checkBoxSaveCommandLineHistory);
			this->groupBoxPreferences_General->Controls->Add(this->numericUpDownCommandLineHistoryLimit);
			this->groupBoxPreferences_General->Controls->Add(this->checkBoxCheckForUpdatesOnStartup);
			this->groupBoxPreferences_General->Location = System::Drawing::Point(12, 12);
			this->groupBoxPreferences_General->Name = L"groupBoxPreferences_General";
			this->groupBoxPreferences_General->Size = System::Drawing::Size(260, 90);
			this->groupBoxPreferences_General->TabIndex = 0;
			this->groupBoxPreferences_General->TabStop = false;
			this->groupBoxPreferences_General->Text = L"General";
			// 
			// Preferences
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(284, 359);
			this->Controls->Add(this->groupBoxPreferences_General);
			this->Controls->Add(this->groupBoxPreferences_Processing);
			this->Controls->Add(this->groupBoxPreferences_Tags);
			this->Controls->Add(this->buttonOkPreferences);
			this->FormBorderStyle = System::Windows::Forms::FormBorderStyle::FixedSingle;
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->MaximizeBox = false;
			this->Name = L"Preferences";
			this->StartPosition = System::Windows::Forms::FormStartPosition::CenterParent;
			this->Text = L"Preferences";
			(cli::safe_cast<System::ComponentModel::ISupportInitialize^>(this->numericUpDownCommandLineHistoryLimit))->EndInit();
			this->groupBoxPreferences_Tags->ResumeLayout(false);
			this->groupBoxPreferences_Tags->PerformLayout();
			this->groupBoxPreferences_Processing->ResumeLayout(false);
			this->groupBoxPreferences_Processing->PerformLayout();
			this->groupBoxPreferences_General->ResumeLayout(false);
			this->groupBoxPreferences_General->PerformLayout();
			this->ResumeLayout(false);

		}
#pragma endregion

		// =====================================================================
		//  EVENT HANDLERS
		// =====================================================================

	private: System::Void checkBoxSaveCommandLineHistory_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		// Enable the limit editor only when history saving is active.
		numericUpDownCommandLineHistoryLimit->Enabled = checkBoxSaveCommandLineHistory->Checked;
	}
	private: System::Void checkBoxDontPreserveTimestampsPermissions_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		bool enabled = checkBoxDontPreserveTimestampsPermissions->Checked;
		checkBoxStripReadOnlyInput->Enabled = enabled;
		checkBoxStripReadOnlyOutput->Enabled = enabled;
	}
	private: System::Void checkBoxPreferences_Show_View_Tags_Button_CheckedChanged(System::Object^ sender, System::EventArgs^ e)
	{
		// Notify Form1 so it can show/hide the "View tags" button.
		ShowViewTagsButtonChanged(this, EventArgs::Empty);
	}
	private: System::Void buttonOkPreferences_Click(System::Object^ sender, System::EventArgs^ e)
	{
		this->DialogResult = ::DialogResult::OK;
		this->Close();
	}
	};
}
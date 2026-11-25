#pragma once
using namespace System;
using namespace System::ComponentModel;
using namespace System::Windows::Forms;
using namespace System::Drawing;

namespace FLACfrontend {

	/// <summary>
	/// Form for viewing tags and album groups.
	/// Two modes:
	///   - ViewOnly: standalone viewer (called from View Tags button).
	///   - PreviewBeforeEncode: modal dialog shown before encoding, with Continue/Cancel.
	/// </summary>
	public ref class TagViewer : public System::Windows::Forms::Form
	{
	public:

		// =====================================================================
		//  PUBLIC ENUMS
		// =====================================================================

		enum class ViewerMode {
			ViewOnly,
			PreviewBeforeEncode,
		};

		enum class InitialTab {
			Tags,
			AlbumGroups,
		};

		// =====================================================================
		//  CONSTRUCTOR
		// =====================================================================

		TagViewer(void)
		{
			InitializeComponent();
			// The designer hard-codes Consolas, which does not ship with Windows XP.
			// GDI+ silently substitutes a proportional font (Microsoft Sans Serif)
			// in that case, so the report columns lose their alignment.
			// Pick the first monospaced font that is actually installed, keeping
			// the Cyrillic GDI char set (204) used by the designer.
			// All three candidates are WGL4-compliant and cover Cyrillic/Greek.
			try
			{
				array<String^>^ candidates = gcnew array<String^>(3) {
					L"Consolas", L"Lucida Console", L"Courier New"
				};
				System::Drawing::Text::InstalledFontCollection^ installed =
					gcnew System::Drawing::Text::InstalledFontCollection();
				array<System::Drawing::FontFamily^>^ families = installed->Families;
				String^ chosen = nullptr;
				for each (String ^ candidate in candidates)
				{
					for each (System::Drawing::FontFamily ^ family in families)
					{
						if (String::Equals(family->Name, candidate, StringComparison::OrdinalIgnoreCase))
						{
							chosen = candidate;
							break;
						}
					}
					if (chosen != nullptr) break;
				}
				if (chosen != nullptr)
				{
					richTextBoxTags->Font = gcnew System::Drawing::Font(
						chosen, 9.0f, System::Drawing::FontStyle::Regular,
						System::Drawing::GraphicsUnit::Point, static_cast<System::Byte>(204));
					richTextBoxAlbumGroups->Font = gcnew System::Drawing::Font(
						chosen, 9.0f, System::Drawing::FontStyle::Regular,
						System::Drawing::GraphicsUnit::Point, static_cast<System::Byte>(204));
				}
			}
			catch (Exception^)
			{
				// Font enumeration or creation failed - keep the designer font.
				// A missing font must never prevent the viewer from opening.
			}
			ApplyMode(ViewerMode::ViewOnly, InitialTab::Tags, "Tag Viewer"); // Default: view-only, Tags tab.
		}

		// =====================================================================
		//  PUBLIC API
		// =====================================================================

		/// <summary>
		/// Configure which buttons are visible and which tab is active.
		/// Call this right after construction, before ShowDialog.
		/// </summary>
		void ApplyMode(ViewerMode mode, InitialTab initialTab, String^ windowTitle)
		{
			this->currentMode = mode;
			this->Text = windowTitle;
			bool preview = (mode == ViewerMode::PreviewBeforeEncode);
			buttonTagViewer_Continue->Visible = preview;
			buttonTagViewer_Cancel->Visible = preview;
			// Continue is the default button only in preview mode.
			this->AcceptButton = preview ? buttonTagViewer_Continue : nullptr;
			this->CancelButton = buttonTagViewer_Cancel;
			tabControlTagView->SelectedIndex = (initialTab == InitialTab::Tags) ? 0 : 1;
		}

		void SetText(String^ text) {
			richTextBoxTags->Text = text;
			richTextBoxTags->Select(0, 0);
		}

		void SetAlbumGroupsText(String^ text) {
			richTextBoxAlbumGroups->Text = text;
			richTextBoxAlbumGroups->Select(0, 0);
		}

	protected:

		// =====================================================================
		//  DESTRUCTOR
		// =====================================================================

		/// <summary>
		/// Clean up any resources being used.
		/// </summary>
		~TagViewer()
		{
			if (components)
			{
				delete components;
			}
		}

	private:

		// =====================================================================
		//  PRIVATE FIELDS - FORM STATE
		// =====================================================================

		ViewerMode currentMode;

		// =====================================================================
		//  PRIVATE FIELDS - MAIN CONTENT CONTROLS
		// =====================================================================

		System::Windows::Forms::TabControl^ tabControlTagView;
		System::Windows::Forms::TabPage^ tabPage_View_Tags;
		System::Windows::Forms::TabPage^ tabPage_View_Album_Groups;
		System::Windows::Forms::RichTextBox^ richTextBoxTags;
		System::Windows::Forms::RichTextBox^ richTextBoxAlbumGroups;

		// =====================================================================
		//  PRIVATE FIELDS - ACTION BUTTONS
		// =====================================================================

		System::Windows::Forms::Button^ buttonTagViewer_Continue;
		System::Windows::Forms::Button^ buttonTagViewer_Cancel;
		System::Windows::Forms::Button^ button_TagViewer_Copy;

		// =====================================================================
		//  PRIVATE FIELDS - OPTIONS AND HELPERS
		// =====================================================================

	public:
		// Exposed because Preferences dialog toggles it externally.
		System::Windows::Forms::CheckBox^ checkBoxTagViewer_Show_View_Tags_Window;

	private:
		System::Windows::Forms::ToolTip^ toolTipTagViewer;

		/// <summary>
		/// Required designer variable.
		/// </summary>
		System::ComponentModel::IContainer^ components;

#pragma region Windows Form Designer generated code
		/// <summary>
		/// Required method for Designer support - do not modify
		/// the contents of this method with the code editor.
		/// </summary>
		void InitializeComponent(void)
		{
			this->components = (gcnew System::ComponentModel::Container());
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(TagViewer::typeid));
			this->richTextBoxTags = (gcnew System::Windows::Forms::RichTextBox());
			this->checkBoxTagViewer_Show_View_Tags_Window = (gcnew System::Windows::Forms::CheckBox());
			this->toolTipTagViewer = (gcnew System::Windows::Forms::ToolTip(this->components));
			this->buttonTagViewer_Continue = (gcnew System::Windows::Forms::Button());
			this->buttonTagViewer_Cancel = (gcnew System::Windows::Forms::Button());
			this->tabControlTagView = (gcnew System::Windows::Forms::TabControl());
			this->tabPage_View_Tags = (gcnew System::Windows::Forms::TabPage());
			this->tabPage_View_Album_Groups = (gcnew System::Windows::Forms::TabPage());
			this->richTextBoxAlbumGroups = (gcnew System::Windows::Forms::RichTextBox());
			this->button_TagViewer_Copy = (gcnew System::Windows::Forms::Button());
			this->tabControlTagView->SuspendLayout();
			this->tabPage_View_Tags->SuspendLayout();
			this->tabPage_View_Album_Groups->SuspendLayout();
			this->SuspendLayout();
			// 
			// richTextBoxTags
			// 
			this->richTextBoxTags->Dock = System::Windows::Forms::DockStyle::Fill;
			this->richTextBoxTags->Font = (gcnew System::Drawing::Font(L"Consolas", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(204)));
			this->richTextBoxTags->HideSelection = false;
			this->richTextBoxTags->Location = System::Drawing::Point(3, 3);
			this->richTextBoxTags->MaxLength = 0;
			this->richTextBoxTags->Name = L"richTextBoxTags";
			this->richTextBoxTags->ReadOnly = true;
			this->richTextBoxTags->Size = System::Drawing::Size(748, 477);
			this->richTextBoxTags->TabIndex = 0;
			this->richTextBoxTags->Text = L"";
			// 
			// checkBoxTagViewer_Show_View_Tags_Window
			// 
			this->checkBoxTagViewer_Show_View_Tags_Window->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left));
			this->checkBoxTagViewer_Show_View_Tags_Window->AutoSize = true;
			this->checkBoxTagViewer_Show_View_Tags_Window->Location = System::Drawing::Point(93, 531);
			this->checkBoxTagViewer_Show_View_Tags_Window->Name = L"checkBoxTagViewer_Show_View_Tags_Window";
			this->checkBoxTagViewer_Show_View_Tags_Window->Size = System::Drawing::Size(191, 17);
			this->checkBoxTagViewer_Show_View_Tags_Window->TabIndex = 2;
			this->checkBoxTagViewer_Show_View_Tags_Window->Text = L"Show this window before encoding";
			this->toolTipTagViewer->SetToolTip(this->checkBoxTagViewer_Show_View_Tags_Window, L"Show this window before\r\nencoding with Album ReplayGain by Tags");
			this->checkBoxTagViewer_Show_View_Tags_Window->UseVisualStyleBackColor = true;
			this->checkBoxTagViewer_Show_View_Tags_Window->Visible = false;
			// 
			// buttonTagViewer_Continue
			// 
			this->buttonTagViewer_Continue->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Right));
			this->buttonTagViewer_Continue->DialogResult = System::Windows::Forms::DialogResult::OK;
			this->buttonTagViewer_Continue->Location = System::Drawing::Point(616, 527);
			this->buttonTagViewer_Continue->Name = L"buttonTagViewer_Continue";
			this->buttonTagViewer_Continue->Size = System::Drawing::Size(75, 23);
			this->buttonTagViewer_Continue->TabIndex = 3;
			this->buttonTagViewer_Continue->Text = L"Continue";
			this->toolTipTagViewer->SetToolTip(this->buttonTagViewer_Continue, L"Continue Encode");
			this->buttonTagViewer_Continue->UseVisualStyleBackColor = true;
			this->buttonTagViewer_Continue->Visible = false;
			// 
			// buttonTagViewer_Cancel
			// 
			this->buttonTagViewer_Cancel->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Right));
			this->buttonTagViewer_Cancel->DialogResult = System::Windows::Forms::DialogResult::Cancel;
			this->buttonTagViewer_Cancel->Location = System::Drawing::Point(697, 527);
			this->buttonTagViewer_Cancel->Name = L"buttonTagViewer_Cancel";
			this->buttonTagViewer_Cancel->Size = System::Drawing::Size(75, 23);
			this->buttonTagViewer_Cancel->TabIndex = 4;
			this->buttonTagViewer_Cancel->Text = L"Cancel";
			this->toolTipTagViewer->SetToolTip(this->buttonTagViewer_Cancel, L"Cancel Encode");
			this->buttonTagViewer_Cancel->UseVisualStyleBackColor = true;
			this->buttonTagViewer_Cancel->Visible = false;
			// 
			// tabControlTagView
			// 
			this->tabControlTagView->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->tabControlTagView->Controls->Add(this->tabPage_View_Tags);
			this->tabControlTagView->Controls->Add(this->tabPage_View_Album_Groups);
			this->tabControlTagView->Location = System::Drawing::Point(12, 12);
			this->tabControlTagView->Name = L"tabControlTagView";
			this->tabControlTagView->SelectedIndex = 0;
			this->tabControlTagView->Size = System::Drawing::Size(762, 509);
			this->tabControlTagView->TabIndex = 0;
			// 
			// tabPage_View_Tags
			// 
			this->tabPage_View_Tags->Controls->Add(this->richTextBoxTags);
			this->tabPage_View_Tags->Location = System::Drawing::Point(4, 22);
			this->tabPage_View_Tags->Name = L"tabPage_View_Tags";
			this->tabPage_View_Tags->Padding = System::Windows::Forms::Padding(3);
			this->tabPage_View_Tags->Size = System::Drawing::Size(754, 483);
			this->tabPage_View_Tags->TabIndex = 0;
			this->tabPage_View_Tags->Text = L"Tags";
			this->tabPage_View_Tags->UseVisualStyleBackColor = true;
			// 
			// tabPage_View_Album_Groups
			// 
			this->tabPage_View_Album_Groups->Controls->Add(this->richTextBoxAlbumGroups);
			this->tabPage_View_Album_Groups->Location = System::Drawing::Point(4, 22);
			this->tabPage_View_Album_Groups->Name = L"tabPage_View_Album_Groups";
			this->tabPage_View_Album_Groups->Padding = System::Windows::Forms::Padding(3);
			this->tabPage_View_Album_Groups->Size = System::Drawing::Size(754, 483);
			this->tabPage_View_Album_Groups->TabIndex = 1;
			this->tabPage_View_Album_Groups->Text = L"Album groups";
			this->tabPage_View_Album_Groups->UseVisualStyleBackColor = true;
			// 
			// richTextBoxAlbumGroups
			// 
			this->richTextBoxAlbumGroups->Dock = System::Windows::Forms::DockStyle::Fill;
			this->richTextBoxAlbumGroups->Font = (gcnew System::Drawing::Font(L"Consolas", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(204)));
			this->richTextBoxAlbumGroups->HideSelection = false;
			this->richTextBoxAlbumGroups->Location = System::Drawing::Point(3, 3);
			this->richTextBoxAlbumGroups->MaxLength = 0;
			this->richTextBoxAlbumGroups->Name = L"richTextBoxAlbumGroups";
			this->richTextBoxAlbumGroups->ReadOnly = true;
			this->richTextBoxAlbumGroups->Size = System::Drawing::Size(748, 477);
			this->richTextBoxAlbumGroups->TabIndex = 0;
			this->richTextBoxAlbumGroups->Text = L"";
			// 
			// button_TagViewer_Copy
			// 
			this->button_TagViewer_Copy->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Bottom | System::Windows::Forms::AnchorStyles::Left));
			this->button_TagViewer_Copy->Location = System::Drawing::Point(12, 527);
			this->button_TagViewer_Copy->Name = L"button_TagViewer_Copy";
			this->button_TagViewer_Copy->Size = System::Drawing::Size(75, 23);
			this->button_TagViewer_Copy->TabIndex = 1;
			this->button_TagViewer_Copy->Text = L"Copy";
			this->button_TagViewer_Copy->UseVisualStyleBackColor = true;
			this->button_TagViewer_Copy->Click += gcnew System::EventHandler(this, &TagViewer::button_TagViewer_Copy_Click);
			// 
			// TagViewer
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->CancelButton = this->buttonTagViewer_Cancel;
			this->ClientSize = System::Drawing::Size(784, 561);
			this->Controls->Add(this->tabControlTagView);
			this->Controls->Add(this->button_TagViewer_Copy);
			this->Controls->Add(this->checkBoxTagViewer_Show_View_Tags_Window);
			this->Controls->Add(this->buttonTagViewer_Continue);
			this->Controls->Add(this->buttonTagViewer_Cancel);
			this->DoubleBuffered = true;
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->MinimumSize = System::Drawing::Size(600, 400);
			this->Name = L"TagViewer";
			this->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			this->Text = L"Tag Viewer";
			this->Shown += gcnew System::EventHandler(this, &TagViewer::TagViewer_Shown);
			this->tabControlTagView->ResumeLayout(false);
			this->tabPage_View_Tags->ResumeLayout(false);
			this->tabPage_View_Album_Groups->ResumeLayout(false);
			this->ResumeLayout(false);
			this->PerformLayout();
		}
#pragma endregion

		// =====================================================================
		//  EVENT HANDLERS
		// =====================================================================

	private: System::Void TagViewer_Shown(System::Object^ sender, System::EventArgs^ e)
	{
		// Focus the active tab's text box when the form is shown.
		if (tabControlTagView->SelectedIndex == 0)
			this->ActiveControl = richTextBoxTags;
		else
			this->ActiveControl = richTextBoxAlbumGroups;
	}

	private: System::Void button_TagViewer_Copy_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// Copy the content of the currently active tab to clipboard.
		String^ text;
		if (tabControlTagView->SelectedIndex == 0)
			text = richTextBoxTags->Text;
		else
			text = richTextBoxAlbumGroups->Text;
		if (!String::IsNullOrEmpty(text))
			Clipboard::SetText(text);
	}
	};
}
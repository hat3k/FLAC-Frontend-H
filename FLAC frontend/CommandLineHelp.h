#pragma once
using namespace System;
using namespace System::ComponentModel;
using namespace System::Windows::Forms;
using namespace System::Drawing;

namespace FLACfrontend {

	/// <summary>
	/// Non-modal help window for flac.exe command-line options with search.
	/// </summary>
	public ref class CommandLineHelp : public System::Windows::Forms::Form
	{
	public:

		// =====================================================================
		//  CONSTRUCTOR / PUBLIC API
		// =====================================================================

		CommandLineHelp(void)
		{
			// Search state. lastSearchPos = start index of the last match
			// found (-1 = no previous match in the current search).
			lastSearchPos = -1;
			lastSearchText = nullptr;
			currentHighlightPos = -1;

			InitializeComponent();

			// Choose a monospaced font that is actually installed.
			SetAppropriateFont();

			// Match highlight colors.
			matchColorAll = System::Drawing::Color::Yellow;
			matchColorCurrent = System::Drawing::Color::Orange;
		}

		void SetText(String^ text)
		{
			richTextBoxCommandLineHelp->Text = text;
			richTextBoxCommandLineHelp->Select(0, 0);
			lastSearchText = nullptr;    // fresh text: drop stale search state
			currentHighlightPos = -1;
		}

	protected:

		// =====================================================================
		//  DESTRUCTOR
		// =====================================================================

		~CommandLineHelp()
		{
			if (components)
			{
				delete components;
			}
		}

	private:

		// =====================================================================
		//  CONTROLS AND SEARCH STATE
		// =====================================================================

		System::Windows::Forms::RichTextBox^ richTextBoxCommandLineHelp;
		System::Windows::Forms::TextBox^ textBoxCommandLineHelpSearch;
		System::Windows::Forms::Button^ buttonCommandLineHelpFind;

		int lastSearchPos;
		String^ lastSearchText;
		int currentHighlightPos;   // start of the match shown in matchColorCurrent (-1 = none)

		// Match highlight colors.
		System::Drawing::Color matchColorAll;
		System::Drawing::Color matchColorCurrent;
		System::Windows::Forms::ToolTip^ toolTip1;
		System::ComponentModel::IContainer^ components;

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
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(CommandLineHelp::typeid));
			this->richTextBoxCommandLineHelp = (gcnew System::Windows::Forms::RichTextBox());
			this->textBoxCommandLineHelpSearch = (gcnew System::Windows::Forms::TextBox());
			this->buttonCommandLineHelpFind = (gcnew System::Windows::Forms::Button());
			this->toolTip1 = (gcnew System::Windows::Forms::ToolTip(this->components));
			this->SuspendLayout();
			//
			// richTextBoxCommandLineHelp
			//
			this->richTextBoxCommandLineHelp->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Bottom)
				| System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->richTextBoxCommandLineHelp->Font = (gcnew System::Drawing::Font(L"Consolas", 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(204)));
			this->richTextBoxCommandLineHelp->HideSelection = false;
			this->richTextBoxCommandLineHelp->Location = System::Drawing::Point(0, 46);
			this->richTextBoxCommandLineHelp->Name = L"richTextBoxCommandLineHelp";
			this->richTextBoxCommandLineHelp->ReadOnly = true;
			this->richTextBoxCommandLineHelp->Size = System::Drawing::Size(624, 394);
			this->richTextBoxCommandLineHelp->TabIndex = 2;
			this->richTextBoxCommandLineHelp->Text = L"";
			//
			// textBoxCommandLineHelpSearch
			//
			this->textBoxCommandLineHelpSearch->Anchor = static_cast<System::Windows::Forms::AnchorStyles>(((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Left)
				| System::Windows::Forms::AnchorStyles::Right));
			this->textBoxCommandLineHelpSearch->Location = System::Drawing::Point(12, 13);
			this->textBoxCommandLineHelpSearch->Name = L"textBoxCommandLineHelpSearch";
			this->textBoxCommandLineHelpSearch->Size = System::Drawing::Size(519, 20);
			this->textBoxCommandLineHelpSearch->TabIndex = 0;
			this->textBoxCommandLineHelpSearch->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &CommandLineHelp::textBoxCommandLineHelpSearch_KeyDown);
			//
			// buttonCommandLineHelpFind
			//
			this->buttonCommandLineHelpFind->Anchor = static_cast<System::Windows::Forms::AnchorStyles>((System::Windows::Forms::AnchorStyles::Top | System::Windows::Forms::AnchorStyles::Right));
			this->buttonCommandLineHelpFind->Location = System::Drawing::Point(537, 12);
			this->buttonCommandLineHelpFind->Name = L"buttonCommandLineHelpFind";
			this->buttonCommandLineHelpFind->Size = System::Drawing::Size(75, 22);
			this->buttonCommandLineHelpFind->TabIndex = 1;
			this->buttonCommandLineHelpFind->Text = L"Find/Next";
			this->toolTip1->SetToolTip(this->buttonCommandLineHelpFind, L"Find next: Enter / F3 / click.\r\nFind previous: Shift+Click / Shift+Enter / Shift+"
				L"F3.");
			this->buttonCommandLineHelpFind->UseVisualStyleBackColor = true;
			this->buttonCommandLineHelpFind->Click += gcnew System::EventHandler(this, &CommandLineHelp::buttonCommandLineHelpFind_Click);
			//
			// CommandLineHelp
			//
			this->AcceptButton = this->buttonCommandLineHelpFind;
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->ClientSize = System::Drawing::Size(624, 441);
			this->Controls->Add(this->textBoxCommandLineHelpSearch);
			this->Controls->Add(this->buttonCommandLineHelpFind);
			this->Controls->Add(this->richTextBoxCommandLineHelp);
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->KeyPreview = true;
			this->MinimumSize = System::Drawing::Size(400, 400);
			this->Name = L"CommandLineHelp";
			this->StartPosition = System::Windows::Forms::FormStartPosition::Manual;
			this->Text = L"Command-line help";
			this->Deactivate += gcnew System::EventHandler(this, &CommandLineHelp::CommandLineHelp_Deactivate);
			this->Shown += gcnew System::EventHandler(this, &CommandLineHelp::CommandLineHelp_Shown);
			this->KeyDown += gcnew System::Windows::Forms::KeyEventHandler(this, &CommandLineHelp::Form_KeyDown);
			this->KeyUp += gcnew System::Windows::Forms::KeyEventHandler(this, &CommandLineHelp::Form_KeyUp);
			this->ResumeLayout(false);
			this->PerformLayout();
		}
#pragma endregion

		// =====================================================================
		//  EVENT HANDLERS
		// =====================================================================

	private: System::Void CommandLineHelp_Shown(System::Object^ sender, System::EventArgs^ e)
	{
		// Put focus into the search box when the window appears.
		this->ActiveControl = textBoxCommandLineHelpSearch;
		textBoxCommandLineHelpSearch->Select(0, 0);
	}
	private: System::Void buttonCommandLineHelpFind_Click(System::Object^ sender, System::EventArgs^ e)
	{
		// Shift+Click = find previous (modifier state is read at click time).
		FindTextInHelp((System::Windows::Forms::Control::ModifierKeys & Keys::Shift) != Keys::Shift);
	}
	private: System::Void textBoxCommandLineHelpSearch_KeyDown(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e)
	{
		if (e->KeyCode == Keys::Enter)
		{
			FindTextInHelp(!e->Shift);   // Enter = next, Shift+Enter = previous
			e->Handled = true;
			e->SuppressKeyPress = true;
		}
	}
	private: System::Void Form_KeyDown(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e)
	{
		UpdateFindButtonLabel();     // keep the Find button label in sync with Shift
		if (e->KeyCode == Keys::F3)
		{
			FindTextInHelp(!e->Shift);   // F3 = next, Shift+F3 = previous
			e->Handled = true;
			e->SuppressKeyPress = true;
		}
		else if (e->Control && e->KeyCode == Keys::F)
		{
			textBoxCommandLineHelpSearch->Focus();
			textBoxCommandLineHelpSearch->SelectAll();
			e->Handled = true;
			e->SuppressKeyPress = true;
		}
	}
	private: System::Void Form_KeyUp(System::Object^ sender, System::Windows::Forms::KeyEventArgs^ e)
	{
		UpdateFindButtonLabel();     // Shift released -> restore Find/Next
	}
	private: System::Void CommandLineHelp_Deactivate(System::Object^ sender, System::EventArgs^ e)
	{
		// Form lost focus; Shift state is unknown after re-activation,
		// restore the default label (the next key event will re-sync it).
		buttonCommandLineHelpFind->Text = L"Find/Next";
	}

		   // =====================================================================
		   //  SEARCH AND FONT HELPERS
		   // =====================================================================

	private: bool IsFontInstalled(String^ fontName)
	{
		System::Drawing::Text::InstalledFontCollection^ fonts = gcnew System::Drawing::Text::InstalledFontCollection();
		for each (System::Drawing::FontFamily ^ family in fonts->Families)
		{
			if (family->Name == fontName)
				return true;
		}
		return false;
	}
	private: void SetAppropriateFont()
	{
		String^ preferredFont = "Consolas";
		String^ fallbackFont = "Lucida Console";

		if (IsFontInstalled(preferredFont))
		{
			richTextBoxCommandLineHelp->Font = gcnew System::Drawing::Font(preferredFont, 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point);
		}
		else
		{
			richTextBoxCommandLineHelp->Font = gcnew System::Drawing::Font(fallbackFont, 9, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point);
		}
	}
	private: void UpdateFindButtonLabel()
	{
		bool shiftDown = (System::Windows::Forms::Control::ModifierKeys & Keys::Shift) == Keys::Shift;
		buttonCommandLineHelpFind->Text = shiftDown ? L"Find/Prev" : L"Find/Next";
	}
	private: void ApplyHighlight(int start, int length, System::Drawing::Color color)
	{
		RichTextBox^ rtb = richTextBoxCommandLineHelp;
		rtb->SelectionStart = start;
		rtb->SelectionLength = length;
		rtb->SelectionBackColor = color;
	}
	private: void HighlightAllMatches(String^ searchText)
	{
		RichTextBox^ rtb = richTextBoxCommandLineHelp;
		String^ text = rtb->Text;
		int pos = 0;
		while (true)
		{
			// Every occurrence, including overlapping ones ("aaa" / "aa"):
			// advance by one so no match start is missed.
			int p = text->IndexOf(searchText, pos, StringComparison::OrdinalIgnoreCase);
			if (p < 0)
				break;
			ApplyHighlight(p, searchText->Length, matchColorAll);
			pos = p + 1;
		}
	}
	private: void ClearAllHighlight()
	{
		RichTextBox^ rtb = richTextBoxCommandLineHelp;
		if (lastSearchText == nullptr)
			return;
		int selStart = rtb->SelectionStart;
		int selLen = rtb->SelectionLength;
		rtb->SelectAll();
		rtb->SelectionBackColor = rtb->BackColor;
		rtb->SelectionStart = selStart;
		rtb->SelectionLength = selLen;
		lastSearchText = nullptr;
		lastSearchPos = -1;
		currentHighlightPos = -1;
	}
	private: void FindTextInHelp(bool forward)
	{
		String^ searchText = textBoxCommandLineHelpSearch->Text;
		if (String::IsNullOrEmpty(searchText))
		{
			// Search box cleared: remove highlighting and reset the search.
			ClearAllHighlight();
			return;
		}

		RichTextBox^ rtb = richTextBoxCommandLineHelp;
		int textLen = rtb->Text->Length;

		// Restart search if the search text has changed.
		if (searchText != lastSearchText)
		{
			ClearAllHighlight();             // wipes old colors and search state
			lastSearchText = searchText;
			HighlightAllMatches(searchText); // paint every occurrence
		}

		int foundIndex = -1;

		if (forward)
		{
			// Start after the end of the previous match (from the top on a fresh search).
			int startPos = (lastSearchPos >= 0) ? lastSearchPos + searchText->Length : 0;
			if (startPos < textLen)
				foundIndex = rtb->Find(searchText, startPos, textLen, RichTextBoxFinds::None);
		}
		else
		{
			// Start before the beginning of the previous match (from the bottom on a
			// fresh search). LastIndexOf is used instead of RichTextBoxFinds::Reverse
			// because Find() with Reverse has poorly documented boundary behaviour,
			// while LastIndexOf mirrors the case-insensitive matching of
			// Find(..., RichTextBoxFinds::None) and gives exact control of the
			// exclusion boundary (the current match is never re-found).
			int startIndex = (lastSearchPos >= 0) ? lastSearchPos - 1 : textLen - 1;
			if (startIndex >= 0)
				foundIndex = rtb->Text->LastIndexOf(searchText, startIndex, StringComparison::OrdinalIgnoreCase);
		}

		if (foundIndex >= 0)
		{
			lastSearchPos = foundIndex;  // start of the current match
			if (currentHighlightPos >= 0 && currentHighlightPos != foundIndex)
				ApplyHighlight(currentHighlightPos, searchText->Length, matchColorAll);  // demote previous current
			ApplyHighlight(foundIndex, searchText->Length, matchColorCurrent);           // emphasize current
			currentHighlightPos = foundIndex;
			rtb->SelectionStart = foundIndex;
			rtb->SelectionLength = searchText->Length;
			rtb->Focus();
			return;
		}

		// Not found in the remaining range: wrap around once, or give up.
		if (lastSearchPos >= 0)
		{
			if (forward) {
				MessageBox::Show("Reached end of file. Searching from the beginning.", "Find", MessageBoxButtons::OK, MessageBoxIcon::Information);
			}
			else {
				MessageBox::Show("Reached top of file. Searching from the end.", "Find", MessageBoxButtons::OK, MessageBoxIcon::Information);
			}
			lastSearchPos = -1;
			FindTextInHelp(forward);     // retry over the whole document
			return;
		}

		MessageBox::Show("Text not found.", "Find", MessageBoxButtons::OK, MessageBoxIcon::Information);
		lastSearchPos = -1;
	}
	};
}
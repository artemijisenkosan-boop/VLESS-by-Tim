#pragma once

#include <fstream>
#include <windows.h>
#pragma comment(lib, "wininet.lib")


namespace VlessClient {

	using namespace System;
	using namespace System::ComponentModel;
	using namespace System::Collections;
	using namespace System::Windows::Forms;
	using namespace System::Data;
	using namespace System::Drawing;
	using namespace System::Diagnostics;
	using namespace System::IO;
	using namespace Microsoft::Win32;
	using namespace System::Runtime::InteropServices;

	public ref class MyForm : public System::Windows::Forms::Form
	{
	private:
		Process^ xrayProcess;
	private: System::Windows::Forms::Label^ label1;
		   String^ configPath = "config.json";

		// WinAPI для обновления настроек интернета
		[DllImport("wininet.dll", SetLastError = true)]
			static bool InternetSetOption(IntPtr hInternet, int dwOption, IntPtr lpBuffer, int dwBufferLength);

	public:
		MyForm(void)
		{
			InitializeComponent();
		}

	protected:
		~MyForm()
		{
			StopVpn();
			if (components) delete components;
		}

	private:
		System::Windows::Forms::TextBox^ txtLink;
		System::Windows::Forms::Button^ btnStart;
		System::Windows::Forms::Button^ btnStop;

		System::ComponentModel::Container^ components;

#pragma region Windows Form Designer generated code
		void InitializeComponent(void)
		{
			System::ComponentModel::ComponentResourceManager^ resources = (gcnew System::ComponentModel::ComponentResourceManager(MyForm::typeid));
			this->txtLink = (gcnew System::Windows::Forms::TextBox());
			this->btnStart = (gcnew System::Windows::Forms::Button());
			this->btnStop = (gcnew System::Windows::Forms::Button());
			this->label1 = (gcnew System::Windows::Forms::Label());
			this->SuspendLayout();
			// 
			// txtLink
			// 
			this->txtLink->BackColor = System::Drawing::SystemColors::WindowFrame;
			this->txtLink->BorderStyle = System::Windows::Forms::BorderStyle::None;
			this->txtLink->Location = System::Drawing::Point(307, 191);
			this->txtLink->Name = L"txtLink";
			this->txtLink->Size = System::Drawing::Size(370, 13);
			this->txtLink->TabIndex = 0;
			this->txtLink->Text = L"Paste vless:// link here";
			// 
			// btnStart
			// 
			this->btnStart->Location = System::Drawing::Point(404, 262);
			this->btnStart->Name = L"btnStart";
			this->btnStart->Size = System::Drawing::Size(175, 40);
			this->btnStart->TabIndex = 2;
			this->btnStart->Text = L"CONNECT";
			this->btnStart->Click += gcnew System::EventHandler(this, &MyForm::btnStart_Click);
			// 
			// btnStop
			// 
			this->btnStop->Enabled = false;
			this->btnStop->Location = System::Drawing::Point(404, 364);
			this->btnStop->Name = L"btnStop";
			this->btnStop->Size = System::Drawing::Size(175, 40);
			this->btnStop->TabIndex = 1;
			this->btnStop->Text = L"STOP";
			this->btnStop->Click += gcnew System::EventHandler(this, &MyForm::btnStop_Click);
			// 
			// label1
			// 
			this->label1->AutoSize = true;
			this->label1->BackColor = System::Drawing::Color::FromArgb(static_cast<System::Int32>(static_cast<System::Byte>(128)), static_cast<System::Int32>(static_cast<System::Byte>(255)),
				static_cast<System::Int32>(static_cast<System::Byte>(255)));
			this->label1->Font = (gcnew System::Drawing::Font(L"MV Boli", 48, System::Drawing::FontStyle::Regular, System::Drawing::GraphicsUnit::Point,
				static_cast<System::Byte>(0)));
			this->label1->Location = System::Drawing::Point(350, 72);
			this->label1->Name = L"label1";
			this->label1->Size = System::Drawing::Size(292, 85);
			this->label1->TabIndex = 3;
			this->label1->Text = L"Welcome";
			// 
			// MyForm
			// 
			this->AutoScaleDimensions = System::Drawing::SizeF(6, 13);
			this->AutoScaleMode = System::Windows::Forms::AutoScaleMode::Font;
			this->BackColor = System::Drawing::SystemColors::WindowFrame;
			this->BackgroundImage = (cli::safe_cast<System::Drawing::Image^>(resources->GetObject(L"$this.BackgroundImage")));
			this->ClientSize = System::Drawing::Size(984, 595);
			this->Controls->Add(this->label1);
			this->Controls->Add(this->btnStop);
			this->Controls->Add(this->btnStart);
			this->Controls->Add(this->txtLink);
			this->Icon = (cli::safe_cast<System::Drawing::Icon^>(resources->GetObject(L"$this.Icon")));
			this->Name = L"MyForm";
			this->Text = L"VLESS by Tim";
			this->FormClosing += gcnew System::Windows::Forms::FormClosingEventHandler(this, &MyForm::MyForm_FormClosing);
			this->ResumeLayout(false);
			this->PerformLayout();

		}
#pragma endregion

		// --- ЛОГИКА ---

		void SetSystemProxy(bool enable) {
			RegistryKey^ key = Registry::CurrentUser->OpenSubKey("Software\\Microsoft\\Windows\\CurrentVersion\\Internet Settings", true);
			if (enable) {
				key->SetValue("ProxyEnable", 1);
				key->SetValue("ProxyServer", "127.0.0.1:10808");
			}
			else {
				key->SetValue("ProxyEnable", nullptr);
			}
			key->Close();
			InternetSetOption(IntPtr::Zero, 39, IntPtr::Zero, 0); // SETTINGS_CHANGED
			InternetSetOption(IntPtr::Zero, 37, IntPtr::Zero, 0); // REFRESH
		}

		void StartVpn() {
			// Замените блок парсинга внутри StartVpn на этот:
			String^ link = txtLink->Text->Trim();
			if (!link->StartsWith("vless://")) throw gcnew Exception("The link must start with vless://");

			String^ raw = link->Replace("vless://", "");
			// Разделяем на [UUID] и [Остальное]
			array<String^>^ firstSplit = raw->Split('@');
			String^ uuid = firstSplit[0];

			// Разделяем [IP:Port] и [Параметры]
			array<String^>^ secondSplit = firstSplit[1]->Split('?');
			array<String^>^ addressParts = secondSplit[0]->Split(':');
			String^ ip = addressParts[0];
			String^ port = addressParts[1];

			String^ pubKey = "", ^ sni = "", ^ sid = "";
			if (secondSplit->Length > 1) {
				array<String^>^ queryParams = secondSplit[1]->Split('&');
				for each (String ^ p in queryParams) {
					if (p->StartsWith("pbk=")) pubKey = p->Replace("pbk=", "");
					if (p->StartsWith("sni=")) sni = p->Replace("sni=", "");
					if (p->StartsWith("sid=")) sid = p->Replace("sid=", "");
				}
			}

		}

		void StopVpn() {
			if (xrayProcess != nullptr && !xrayProcess->HasExited) {
				xrayProcess->Kill();
			}
			SetSystemProxy(false);
			btnStart->Enabled = true;
			btnStop->Enabled = false;
		}

	private: System::Void btnStart_Click(System::Object^ sender, System::EventArgs^ e) { StartVpn(); }
	private: System::Void btnStop_Click(System::Object^ sender, System::EventArgs^ e) { StopVpn(); }
	private: System::Void MyForm_FormClosing(System::Object^ sender, System::Windows::Forms::FormClosingEventArgs^ e) { StopVpn(); }
	};
}

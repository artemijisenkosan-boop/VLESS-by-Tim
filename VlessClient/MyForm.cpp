#include "MyForm.h" // Убедитесь, что имя файла совпадает с вашим .h файлом

using namespace System;
using namespace System::Windows::Forms;

[STAThreadAttribute] // Обязательно для работы Windows Forms
int main(array<String^>^ args)
{
    // Включаем визуальные стили Windows (красивые кнопки и т.д.)
    Application::EnableVisualStyles();
    Application::SetCompatibleTextRenderingDefault(false);

    // Запускаем вашу форму (замените VlessClient на имя вашего пространства имен из MyForm.h)
    VlessClient::MyForm form;
    Application::Run(% form);

    return 0;
}


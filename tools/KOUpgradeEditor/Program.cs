using System;
using System.Windows.Forms;

namespace KOUpgradeEditor
{
    static class Program
    {
        [STAThread]
        static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.ThreadException += (s, e) => MessageBox.Show("Beklenmeyen hata: " + e.Exception.Message, "Myko Upgrade Editoru", MessageBoxButtons.OK, MessageBoxIcon.Error);
            Application.Run(new UpgradeForm());
        }
    }
}

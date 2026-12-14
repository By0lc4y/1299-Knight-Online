using System;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    internal sealed class NttIcons : TabPage
    {
        readonly ListBox files = new ListBox { Dock = DockStyle.Fill };
        readonly PictureBox preview = new PictureBox { Dock = DockStyle.Right, Width = 180, SizeMode = PictureBoxSizeMode.CenterImage, BackColor = Color.FromArgb(35,35,35) };
        readonly TextBox filter = new TextBox { Dock = DockStyle.Top };
        readonly Label status = new Label { Dock = DockStyle.Bottom, Height = 40, Text = "Paketteki UI klasörünü seçin. Dosya veya ikon numarası ile arayın." };
        string[] paths = new string[0];

        public NttIcons() : base("NTT İkonları")
        {
            var open = new Button { Dock = DockStyle.Top, Text = "UI klasörünü seç", Height = 32 };
            Controls.AddRange(new Control[] { files, preview, filter, open, status });
            open.Click += (s,e) => {
                using (var dlg = new FolderBrowserDialog())
                {
                    if (dlg.ShowDialog() != DialogResult.OK) return;
                    try
                    {
                        paths = Directory.GetFiles(dlg.SelectedPath, "ItemIcon_*.dxt");
                        Array.Sort(paths, StringComparer.OrdinalIgnoreCase);
                        RefreshList();
                    }
                    catch (Exception ex) { status.Text = ex.Message; }
                }
            };
            filter.TextChanged += (s,e) => RefreshList();
            files.SelectedIndexChanged += (s,e) => ShowIcon();
        }

        void RefreshList()
        {
            files.BeginUpdate();
            try
            {
                files.Items.Clear();
                foreach (var path in paths)
                {
                    string file = Path.GetFileNameWithoutExtension(path);
                    long id;
                    if (!long.TryParse(file.Substring(9).Replace("_",""), out id)) continue;
                    string label = id + "   " + file;
                    if (label.IndexOf(filter.Text.Trim(), StringComparison.OrdinalIgnoreCase) >= 0)
                        files.Items.Add(new Entry { PathName = path, Label = label });
                }
            }
            finally { files.EndUpdate(); }
            if (files.Items.Count > 0) files.SelectedIndex = 0;
            else { ClearImage(); status.Text = "Eşleşen ikon yok."; }
        }

        sealed class Entry
        {
            public string PathName, Label;
            public override string ToString() { return Label; }
        }

        void ClearImage()
        {
            var old = preview.Image;
            preview.Image = null;
            if (old != null) old.Dispose();
        }

        void ShowIcon()
        {
            ClearImage();
            var entry = files.SelectedItem as Entry;
            if (entry == null) return;
            try
            {
                var t = KoFiles.LoadTexture(entry.PathName);
                var bmp = new Bitmap(t.W,t.H);
                for (int y=0; y<t.H; y++)
                    for (int x=0; x<t.W; x++)
                        bmp.SetPixel(x,y,Color.FromArgb(t.Argb[y*t.W+x]));
                preview.Image = bmp;
                status.Text = files.Items.Count + " ikon   |   dwIDIcon   " + entry.Label;
            }
            catch (Exception ex) { status.Text = ex.Message; }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && preview != null) ClearImage();
            base.Dispose(disposing);
        }
    }
}

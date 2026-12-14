using System;
using System.Collections.Generic;
using System.Drawing;
using System.IO;
using System.Linq;
using System.Windows.Forms;

namespace KOEditor
{
    public sealed class NttCatalog : TabPage
    {
        readonly ListBox list = new ListBox { Dock = DockStyle.Fill };
        readonly TextBox search = new TextBox { Dock = DockStyle.Top };
        readonly Label status = new Label { Dock = DockStyle.Bottom, Height = 48 };
        readonly PictureBox picture = new PictureBox { Dock = DockStyle.Right, Width = 120,
            SizeMode = PictureBoxSizeMode.CenterImage, BackColor = Color.FromArgb(35,35,35) };
        readonly Func<ClientData> current;
        ClientData client;
        List<Entry> entries = new List<Entry>();

        sealed class Entry
        {
            public int Id;
            public string Label;
            public override string ToString() { return Label; }
        }

        public NttCatalog(Func<ClientData> getClient) : base("NTT Eşyaları")
        {
            current = getClient;
            var refresh = new Button { Text = "Kataloğu yenile", Dock = DockStyle.Top, Height = 32 };
            Controls.AddRange(new Control[] { list, picture, search, refresh, status });
            refresh.Click += (s,e) => Reload();
            VisibleChanged += (s,e) => { if (Visible) Reload(); };
            search.TextChanged += (s,e) => Filter();
            list.SelectedIndexChanged += (s,e) => Preview();
        }

        void Reload()
        {
            entries.Clear();
            client = current();
            try
            {
                if (client == null) throw new InvalidOperationException("Oyun klasörünü seçin.");
                var rows = KoFiles.LoadTable(Path.Combine(client.Root, @"Data\NTT\Item_Org_us.tbl"));
                var active = client.ItemOrg();
                foreach (var pair in rows.OrderBy(x => x.Key))
                {
                    object[] actual;
                    string source = !active.TryGetValue(pair.Key, out actual) ? "eksik" :
                        Convert.ToInt32(actual[1]) < 24 ? "1299 öncelikli" : "NTT";
                    entries.Add(new Entry { Id = checked((int)pair.Key),
                        Label = pair.Key + "   " + pair.Value[2] + "   [" + source + "]" });
                }
                Filter();
            }
            catch (Exception ex) { list.Items.Clear(); ClearPicture(); status.Text = ex.Message; }
        }

        void Filter()
        {
            list.BeginUpdate();
            try
            {
                list.Items.Clear();
                foreach (var item in entries)
                    if (item.Label.IndexOf(search.Text.Trim(), StringComparison.OrdinalIgnoreCase) >= 0)
                        list.Items.Add(item);
            }
            finally { list.EndUpdate(); }
            if (list.Items.Count > 0) list.SelectedIndex = 0;
            else { ClearPicture(); status.Text = "Eşleşme yok."; }
        }

        void ClearPicture()
        {
            var old = picture.Image;
            picture.Image = null;
            if (old != null) old.Dispose();
        }

        void Preview()
        {
            ClearPicture();
            var item = list.SelectedItem as Entry;
            if (item == null) return;
            try
            {
                status.Text = list.Items.Count + " temel kayıt | Aktif ikon: " + client.IconPath(item.Id);
                var t = client.GetIcon(item.Id);
                if (t == null) { status.Text = client.IconProblem(item.Id); return; }
                var bmp = new Bitmap(t.W,t.H);
                for (int y=0; y<t.H; ++y)
                    for (int x=0; x<t.W; ++x)
                        bmp.SetPixel(x,y,Color.FromArgb(t.Argb[y*t.W+x]));
                picture.Image = bmp;
            }
            catch (Exception ex) { status.Text = ex.Message; }
        }

        protected override void Dispose(bool disposing)
        {
            if (disposing && picture != null) ClearPicture();
            base.Dispose(disposing);
        }
    }
}

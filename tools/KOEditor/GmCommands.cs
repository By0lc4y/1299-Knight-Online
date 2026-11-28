using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Text;

namespace KOEditor
{
    // GM komut listesi. Kaynak: docs/GM_Komutlari.txt (exe'nin icine gomulur), boylece editordeki liste
    // sunucuyla birlikte guncellenen dosyayla her zaman ayni olur.
    //   "--- BASLIK ---"         -> grup
    //   "+komut ..." / "/komut"  -> komut (satir basinda)
    //   girintili satirlar        -> aciklama; "Ornek: ..." satiri ornek olur
    public static class GmCommands
    {
        public class Cmd
        {
            public string Group, Command, What, Example;
            public Cmd(string g, string c, string w, string e) { Group = g; Command = c; What = w; Example = e; }
        }

        static Cmd[] _all;
        static string _intro;

        public static Cmd[] All { get { Load(); return _all; } }

        // Dosyanin ilk basligina kadar olan kisim (GM olmak, nasil yazilir)
        public static string Notes { get { Load(); return _intro; } }

        static void Load()
        {
            if (_all != null) return;
            string text = null;
            try
            {
                var asm = typeof(GmCommands).Assembly;
                var name = asm.GetManifestResourceNames().FirstOrDefault(n => n.EndsWith("GM_Komutlari.txt", StringComparison.OrdinalIgnoreCase));
                if (name != null)
                    using (var s = asm.GetManifestResourceStream(name))
                    using (var r = new StreamReader(s, Encoding.UTF8, true))
                        text = r.ReadToEnd();
            }
            catch { }
            if (text == null) { _all = new Cmd[0]; _intro = "GM komut listesi bulunamadi (GM_Komutlari.txt)."; return; }
            Parse(text);
        }

        public static void Parse(string text)
        {
            var list = new List<Cmd>();
            var intro = new StringBuilder();
            string group = null;
            Cmd cur = null;
            var desc = new List<string>();
            Action flush = () =>
            {
                if (cur == null) return;
                cur.What = string.Join(" ", desc.ToArray()).Trim();
                if (string.IsNullOrEmpty(cur.Example)) cur.Example = cur.Command.Split(new[] { "   /   ", "   |   " }, StringSplitOptions.None)[0].Trim();
                list.Add(cur);
                cur = null;
                desc.Clear();
            };

            foreach (var raw in text.Replace("\r\n", "\n").Split('\n'))
            {
                var line = raw.TrimEnd();
                var t = line.Trim();
                if (t.StartsWith("---") && t.EndsWith("---") && t.Length > 6)
                {
                    flush();
                    group = t.Trim('-', ' ');
                    continue;
                }
                if (t.StartsWith("===") || (t.Length > 0 && t.All(ch => ch == '=')))
                {
                    flush();
                    continue;
                }
                if (group == null)
                {
                    if (t.Length > 0 && !t.All(ch => ch == '=')) intro.AppendLine(t);
                    continue;
                }
                bool isCmd = line.Length > 0 && (line[0] == '+' || line[0] == '/');
                if (isCmd)
                {
                    // Ust uste yazilmis ornek komutlar (or. "+mr 750" ve "+mr 750 5") tek komut olur
                    if (cur != null && desc.Count == 0) { cur.Command += "   |   " + t; continue; }
                    flush();
                    cur = new Cmd(group, t, "", null);
                    continue;
                }
                if (t.StartsWith("NOT") && line == t) { flush(); group = "Not"; continue; }
                if (cur == null)
                {
                    if (t.Length > 0) { cur = new Cmd(group, "(bilgi)", "", "-"); desc.Add(t); }
                    continue;
                }
                if (t.Length == 0) continue;
                if (t.StartsWith("Örnek:") || t.StartsWith("Ornek:"))
                {
                    var ex = t.Substring(t.IndexOf(':') + 1).Trim();
                    if (ex.Length >= 2 && ex[0] == '"' && ex[ex.Length - 1] == '"') ex = ex.Substring(1, ex.Length - 2);
                    cur.Example = ex;
                }
                else desc.Add(t);
            }
            flush();
            _all = list.ToArray();
            _intro = intro.ToString().Trim();
        }
    }
}

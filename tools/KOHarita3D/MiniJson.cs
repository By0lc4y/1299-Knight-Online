using System;
using System.Collections;
using System.Collections.Generic;
using System.Globalization;
using System.Text;

namespace KOHarita3D
{
    // Kucuk JSON yazici / okuyucu (System.Web.Extensions'a ihtiyac olmasin diye)
    public static class MiniJson
    {
        static readonly CultureInfo Inv = CultureInfo.InvariantCulture;

        public static string Serialize(object o)
        {
            var sb = new StringBuilder();
            Write(sb, o);
            return sb.ToString();
        }

        static void Write(StringBuilder sb, object o)
        {
            if (o == null) { sb.Append("null"); return; }
            if (o is string) { Str(sb, (string)o); return; }
            if (o is bool) { sb.Append((bool)o ? "true" : "false"); return; }
            if (o is int || o is short || o is long || o is byte || o is sbyte || o is ushort || o is uint)
            { sb.Append(Convert.ToInt64(o).ToString(Inv)); return; }
            if (o is float || o is double || o is decimal)
            { sb.Append(Convert.ToDouble(o).ToString("R", Inv)); return; }
            if (o is IDictionary)
            {
                sb.Append('{'); bool first = true;
                foreach (DictionaryEntry e in (IDictionary)o)
                {
                    if (!first) sb.Append(','); first = false;
                    Str(sb, Convert.ToString(e.Key, Inv)); sb.Append(':'); Write(sb, e.Value);
                }
                sb.Append('}'); return;
            }
            if (o is IEnumerable)
            {
                sb.Append('['); bool first = true;
                foreach (var x in (IEnumerable)o) { if (!first) sb.Append(','); first = false; Write(sb, x); }
                sb.Append(']'); return;
            }
            // anonim / duz nesne: ozellikler
            sb.Append('{'); bool f = true;
            foreach (var p in o.GetType().GetProperties())
            {
                if (!p.CanRead || p.GetIndexParameters().Length > 0) continue;
                if (!f) sb.Append(','); f = false;
                Str(sb, p.Name); sb.Append(':'); Write(sb, p.GetValue(o, null));
            }
            sb.Append('}');
        }

        static void Str(StringBuilder sb, string s)
        {
            sb.Append('"');
            foreach (char c in s)
            {
                switch (c)
                {
                    case '"': sb.Append("\\\""); break;
                    case '\\': sb.Append("\\\\"); break;
                    case '\n': sb.Append("\\n"); break;
                    case '\r': sb.Append("\\r"); break;
                    case '\t': sb.Append("\\t"); break;
                    default:
                        if (c < 0x20) sb.Append("\\u").Append(((int)c).ToString("x4"));
                        else sb.Append(c);
                        break;
                }
            }
            sb.Append('"');
        }

        // Okuma: nesne -> Dictionary<string, object>, dizi -> List<object>, sayi -> double
        public static object Parse(string s)
        {
            int i = 0;
            var v = Value(s, ref i);
            return v;
        }

        static void Ws(string s, ref int i) { while (i < s.Length && char.IsWhiteSpace(s[i])) i++; }

        static object Value(string s, ref int i)
        {
            Ws(s, ref i);
            if (i >= s.Length) throw new FormatException("JSON bitti");
            char c = s[i];
            if (c == '{')
            {
                var d = new Dictionary<string, object>(); i++;
                Ws(s, ref i);
                if (s[i] == '}') { i++; return d; }
                while (true)
                {
                    Ws(s, ref i);
                    string k = (string)Value(s, ref i);
                    Ws(s, ref i);
                    if (s[i] != ':') throw new FormatException("':' bekleniyordu");
                    i++;
                    d[k] = Value(s, ref i);
                    Ws(s, ref i);
                    if (s[i] == ',') { i++; continue; }
                    if (s[i] == '}') { i++; return d; }
                    throw new FormatException("',' ya da '}' bekleniyordu");
                }
            }
            if (c == '[')
            {
                var l = new List<object>(); i++;
                Ws(s, ref i);
                if (s[i] == ']') { i++; return l; }
                while (true)
                {
                    l.Add(Value(s, ref i));
                    Ws(s, ref i);
                    if (s[i] == ',') { i++; continue; }
                    if (s[i] == ']') { i++; return l; }
                    throw new FormatException("',' ya da ']' bekleniyordu");
                }
            }
            if (c == '"')
            {
                var sb = new StringBuilder(); i++;
                while (s[i] != '"')
                {
                    if (s[i] == '\\')
                    {
                        i++;
                        char e = s[i];
                        if (e == 'u') { sb.Append((char)Convert.ToInt32(s.Substring(i + 1, 4), 16)); i += 4; }
                        else sb.Append(e == 'n' ? '\n' : e == 'r' ? '\r' : e == 't' ? '\t' : e == 'b' ? '\b' : e == 'f' ? '\f' : e);
                    }
                    else sb.Append(s[i]);
                    i++;
                }
                i++;
                return sb.ToString();
            }
            if (s.Substring(i).StartsWith("true")) { i += 4; return true; }
            if (s.Substring(i).StartsWith("false")) { i += 5; return false; }
            if (s.Substring(i).StartsWith("null")) { i += 4; return null; }
            int st = i;
            while (i < s.Length && "+-0123456789.eE".IndexOf(s[i]) >= 0) i++;
            return double.Parse(s.Substring(st, i - st), Inv);
        }
    }
}

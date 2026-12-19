#!/usr/bin/env python3
"""Convert spec/draft-lmtlssss-liquidlight-00.md to RFCXML v3 (spec/draft-lmtlssss-liquidlight-00.xml).

The markdown uses a small fixed set of constructs, and this converter accepts exactly that set:

  front matter      key = value lines between two '---' lines
  # Title {#anchor} sections, nested by the number of '#'
  {{anchor}}        cross-reference to a section or table
  [KEY]             citation of a reference declared in the References section
  - item / 1. item  lists (one nested level, indented by three spaces)
  | a | b |         tables, followed by '{#tab-anchor} caption'
  ```kind           blocks: ascii-art and untyped become <artwork>, cddl/json/c become <sourcecode>
  four-space lines  displayed formulas, become <artwork>
  <!-- ... -->      generation markers, dropped

It refuses a construct it does not know, and after writing it checks that every xref target exists and that every
anchor is unique. It does not render the document: xml2rfc is a separate step and is not run here.

Usage: python3 -I tools/md_to_rfcxml.py [in.md] [out.xml]
"""
import os
import re
import sys
from xml.sax.saxutils import escape

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# Structured reference data. The markdown reference lines are checked against the titles here.
REFS = {
    "RFC2119": dict(title="Key words for use in RFCs to Indicate Requirement Levels", authors=[("S.", "Bradner")], date=("March", "1997"),
                    series=[("BCP", "14"), ("RFC", "2119"), ("DOI", "10.17487/RFC2119")], target="https://www.rfc-editor.org/rfc/rfc2119"),
    "RFC6234": dict(title="US Secure Hash Algorithms (SHA and SHA-based HMAC and HKDF)", authors=[("D.", "Eastlake 3rd"), ("T.", "Hansen")],
                    date=("May", "2011"), series=[("RFC", "6234"), ("DOI", "10.17487/RFC6234")], target="https://www.rfc-editor.org/rfc/rfc6234"),
    "RFC8174": dict(title="Ambiguity of Uppercase vs Lowercase in RFC 2119 Key Words", authors=[("B.", "Leiba")], date=("May", "2017"),
                    series=[("BCP", "14"), ("RFC", "8174"), ("DOI", "10.17487/RFC8174")], target="https://www.rfc-editor.org/rfc/rfc8174"),
    "RFC8610": dict(title="Concise Data Definition Language (CDDL): A Notational Convention to Express Concise Binary Object Representation (CBOR) and JSON Data Structures",
                    authors=[("H.", "Birkholz"), ("C.", "Vigano"), ("C.", "Bormann")], date=("June", "2019"),
                    series=[("RFC", "8610"), ("DOI", "10.17487/RFC8610")], target="https://www.rfc-editor.org/rfc/rfc8610"),
    "RFC8949": dict(title="Concise Binary Object Representation (CBOR)", authors=[("C.", "Bormann"), ("P.", "Hoffman")], date=("December", "2020"),
                    series=[("STD", "94"), ("RFC", "8949"), ("DOI", "10.17487/RFC8949")], target="https://www.rfc-editor.org/rfc/rfc8949"),
    "SIPHASH": dict(title="SipHash: a fast short-input PRF", authors=[("J.-P.", "Aumasson"), ("D. J.", "Bernstein")], date=(None, "2012"),
                    content="Progress in Cryptology, INDOCRYPT 2012, Lecture Notes in Computer Science Vol. 7668, pp. 489-508"),
    "SOFTSPACE-04": dict(title="softspace and softerspace: Boundary-Locked and Nested Reversible State Spaces, Nested softspace Thinking, Pure-softspace Training, Boundary-Cut Fanout, and Verifiable Cavity Memory",
                         orgs=["lmtlssss"], date=("December", "2026"), series=[("Internet-Draft", "draft-lmtlssss-softspace-04")],
                         content="Work in Progress"),
    "AQUARIUS-220": dict(title="aquarius: Exact Reading and Writing in a Closed Circulation (Version 2.2.0)", orgs=["lmtlssss"], date=("December", "2026"),
                         series=[("DOI", "10.5281/zenodo.24958314")], target="https://doi.org/10.5281/zenodo.24958314"),
    "BENNETT1973": dict(title="Logical Reversibility of Computation", authors=[("C. H.", "Bennett")], date=("November", "1973"),
                        content="IBM Journal of Research and Development Vol. 17, No. 6, pp. 525-532"),
    "HTML": dict(title="HTML Living Standard", orgs=["WHATWG"], date=(None, None), target="https://html.spec.whatwg.org/"),
    "ISO11898": dict(title="Road vehicles, Controller area network (CAN), Part 1: Data link layer and physical signalling",
                     orgs=["International Organization for Standardization"], date=("December", "2015"), content="ISO 11898-1:2015"),
    "PORTERDUFF1984": dict(title="Compositing Digital Images", authors=[("T.", "Porter"), ("T.", "Duff")], date=("July", "1984"),
                           content="Computer Graphics (SIGGRAPH 84 Proceedings) Vol. 18, No. 3, pp. 253-259"),
    "RESIZE-OBSERVER": dict(title="Resize Observer", orgs=["World Wide Web Consortium"], date=(None, None), content="W3C Working Draft",
                            target="https://www.w3.org/TR/resize-observer/"),
    "RFC7942": dict(title="Improving Awareness of Running Code: The Implementation Status Section", authors=[("Y.", "Sheffer"), ("A.", "Farrel")],
                    date=("July", "2016"), series=[("BCP", "205"), ("RFC", "7942"), ("DOI", "10.17487/RFC7942")], target="https://www.rfc-editor.org/rfc/rfc7942"),
    "SCHLICK1994": dict(title="An Inexpensive BRDF Model for Physically-based Rendering", authors=[("C.", "Schlick")], date=(None, "1994"),
                        content="Computer Graphics Forum Vol. 13, No. 3, pp. 233-246"),
    "SKILLING2004": dict(title="Programming the Hilbert Curve", authors=[("J.", "Skilling")], date=(None, "2004"),
                         content="AIP Conference Proceedings Vol. 707, pp. 381-387"),
    "TOKSVIG2005": dict(title="Mipmapping Normal Maps", authors=[("M.", "Toksvig")], date=(None, "2005"),
                        content="Journal of Graphics Tools Vol. 10, No. 3, pp. 65-71"),
}

HEADING = re.compile(r"^(#{1,4}) (.+?)(?: \{#([a-z0-9-]+)\})?$")
REFLINE = re.compile(r"^\[([A-Z0-9-]+)\]: (.+)$")
TABLECAP = re.compile(r"^\{#(tab-[a-z0-9-]+)\} (.+)$")


class Fail(Exception):
    pass


def inline(text, ref_keys):
    out = escape(text)
    out = re.sub(r"\{\{([a-z0-9-]+)\}\}", lambda m: '<xref target="%s"/>' % m.group(1), out)

    def cite(m):
        return '<xref target="%s"/>' % m.group(1) if m.group(1) in ref_keys else m.group(0)
    out = re.sub(r"\[([A-Z][A-Z0-9-]+)\]", cite, out)
    return out


def reference_xml(key, r, ind):
    p = " " * ind
    lines = ['%s<reference anchor="%s"%s>' % (p, key, ' target="%s"' % r["target"] if r.get("target") else ""), p + "  <front>",
             "%s    <title>%s</title>" % (p, escape(r["title"]))]
    for ini, sur in r.get("authors", []):
        lines.append('%s    <author initials="%s" surname="%s" fullname="%s %s"/>' % (p, ini, sur, ini, sur))
    for org in r.get("orgs", []):
        lines.append("%s    <author><organization>%s</organization></author>" % (p, escape(org)))
    month, year = r["date"]
    if year:
        lines.append("%s    <date %syear=\"%s\"/>" % (p, 'month="%s" ' % month if month else "", year))
    else:
        lines.append(p + "    <date/>")
    lines.append(p + "  </front>")
    for name, value in r.get("series", []):
        lines.append('%s  <seriesInfo name="%s" value="%s"/>' % (p, name, value))
    if r.get("content"):
        lines.append("%s  <refcontent>%s</refcontent>" % (p, escape(r["content"])))
    lines.append(p + "</reference>")
    return lines


def convert(md):
    lines = md.split("\n")
    if lines[0] != "---":
        raise Fail("front matter is missing")
    end = lines.index("---", 1)
    meta = {}
    for ln in lines[1:end]:
        k, v = ln.split("=", 1)
        meta[k.strip()] = v.strip().strip('"')
    body = lines[end + 1:]

    ref_keys = set()
    for ln in body:
        m = REFLINE.match(ln)
        if m:
            ref_keys.add(m.group(1))
    for k in ref_keys:
        if k not in REFS:
            raise Fail("reference %s has no structured entry" % k)

    out, anchors, targets = [], [], []
    year, month, day = meta["date"].split("-")
    months = ["January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"]
    out += ['<?xml version="1.0" encoding="UTF-8"?>',
            '<rfc xmlns:xi="http://www.w3.org/2001/XInclude"', '     ipr="%s"' % meta["ipr"], '     docName="%s"' % meta["docname"],
            '     category="%s"' % meta["category"], '     submissionType="%s"' % meta["submissiontype"], '     tocInclude="true"',
            '     sortRefs="true"', '     symRefs="true"', '     version="3">', "  <front>",
            '    <title abbrev="%s">%s</title>' % (escape(meta["abbrev"]), escape(meta["title"])),
            '    <seriesInfo name="Internet-Draft" value="%s"/>' % meta["docname"],
            '    <author initials="" surname="%s" fullname="%s">' % (meta["author"], meta["author"]),
            "      <organization>%s</organization>" % escape(meta["organization"]), "      <address>",
            "        <email>%s</email>" % meta["email"], "      </address>", "    </author>",
            '    <date year="%s" month="%s" day="%d"/>' % (year, months[int(month) - 1], int(day))]
    for kw in meta["keywords"].split(","):
        out.append("    <keyword>%s</keyword>" % escape(kw.strip()))

    stack = []          # open section levels
    state = {"where": "front", "abstract": False, "refs": None}

    def close_to(level):
        while stack and stack[-1] >= level:
            out.append("  " * (len(stack) + 1) + "</section>")
            stack.pop()

    def ind():
        return "  " * (len(stack) + 2)

    i = 0
    n = len(body)
    pending_refs = []
    while i < n:
        ln = body[i]
        if not ln.strip() or ln.strip().startswith("<!--"):
            i += 1
            continue
        h = HEADING.match(ln)
        if h:
            level, title, anchor = len(h.group(1)), h.group(2), h.group(3)
            if title == "Abstract":
                out.append("    <abstract>")
                state["abstract"] = True
                i += 1
                continue
            if state["abstract"]:
                out.append("    </abstract>")
                out.append("  </front>")
                out.append("  <middle>")
                state["abstract"] = False
                state["where"] = "middle"
            if title == "References" and level == 1:
                close_to(1)
                out.append("  </middle>")
                out.append("  <back>")
                out.append("    <references>")
                out.append("      <name>References</name>")
                state["where"] = "refs"
                i += 1
                continue
            if state["where"] == "refs" and level == 2:
                if state["refs"]:
                    out.append("      </references>")
                out.append("      <references>")
                out.append("        <name>%s</name>" % escape(title))
                state["refs"] = title
                i += 1
                continue
            if state["where"] == "refs" and level == 1:
                out.append("      </references>")
                out.append("    </references>")
                state["where"] = "back"
                state["refs"] = None
            if title.startswith("Appendix: "):
                title = title[len("Appendix: "):]
            close_to(level)
            if not anchor:
                raise Fail("section '%s' has no anchor" % title)
            anchors.append(anchor)
            out.append("  " * (len(stack) + 2) + '<section anchor="%s">' % anchor)
            stack.append(level)
            out.append(ind() + "<name>%s</name>" % inline(title, ref_keys))
            i += 1
            continue
        if state["where"] == "refs":
            m = REFLINE.match(ln)
            if not m:
                raise Fail("unexpected line in references: %s" % ln[:60])
            key, text = m.group(1), m.group(2)
            if REFS[key]["title"] not in text:
                raise Fail("reference %s: the markdown line and the structured title differ" % key)
            out.extend(reference_xml(key, REFS[key], 8))
            anchors.append(key)
            pending_refs.append(key)
            i += 1
            continue
        if ln.startswith("```"):
            kind = ln[3:].strip()
            j = i + 1
            block = []
            while not body[j].startswith("```"):
                block.append(body[j])
                j += 1
            if any("]]>" in b for b in block):
                raise Fail("a block contains the CDATA terminator")
            if kind in ("cddl", "json"):
                out.append(ind() + '<sourcecode type="%s"><![CDATA[' % kind)
                out.extend(block)
                out.append("]]></sourcecode>")
            elif kind == "c":
                out.append(ind() + '<sourcecode type="pseudocode"><![CDATA[')
                out.extend(block)
                out.append("]]></sourcecode>")
            elif kind in ("", "ascii-art"):
                out.append(ind() + '<artwork type="ascii-art"><![CDATA[')
                out.extend(block)
                out.append("]]></artwork>")
            else:
                raise Fail("unknown block kind '%s'" % kind)
            i = j + 1
            continue
        if ln.startswith("    ") and not ln.strip().startswith(("-", "|")):
            block = []
            while i < n and (body[i].startswith("    ") or (not body[i].strip() and i + 1 < n and body[i + 1].startswith("    "))):
                block.append(body[i])
                i += 1
            out.append(ind() + '<artwork type="ascii-art"><![CDATA[')
            out.extend(block)
            out.append("]]></artwork>")
            continue
        if ln.startswith("|"):
            rows = []
            while i < n and body[i].startswith("|"):
                rows.append([c.strip() for c in body[i].strip().strip("|").split("|")])
                i += 1
            while i < n and not body[i].strip():
                i += 1
            cap = TABLECAP.match(body[i]) if i < n else None
            if not cap:
                raise Fail("table without a caption line near: %s" % " | ".join(rows[0])[:60])
            i += 1
            anchors.append(cap.group(1))
            p = ind()
            out.append('%s<table anchor="%s">' % (p, cap.group(1)))
            out.append("%s  <name>%s</name>" % (p, inline(cap.group(2), ref_keys)))
            out.append(p + "  <thead>")
            out.append(p + "    <tr>")
            for c in rows[0]:
                out.append("%s      <th>%s</th>" % (p, inline(c, ref_keys)))
            out.append(p + "    </tr>")
            out.append(p + "  </thead>")
            out.append(p + "  <tbody>")
            for r in rows[2:]:
                if len(r) != len(rows[0]):
                    raise Fail("table %s: a row has %d cells, the header has %d" % (cap.group(1), len(r), len(rows[0])))
                out.append(p + "    <tr>")
                for c in r:
                    out.append("%s      <td>%s</td>" % (p, inline(c, ref_keys)))
                out.append(p + "    </tr>")
            out.append(p + "  </tbody>")
            out.append(p + "</table>")
            continue
        bullet = re.match(r"^(- |\d+\. )", ln)
        if bullet:
            ordered = ln[0].isdigit()
            tag = "ol" if ordered else "ul"
            p = ind()
            out.append("%s<%s>" % (p, tag))
            while i < n and re.match(r"^(- |\d+\. )", body[i]):
                item = re.sub(r"^(- |\d+\. )", "", body[i])
                i += 1
                sub = []
                while i < n and re.match(r"^   +- ", body[i]):
                    sub.append(re.sub(r"^   +- ", "", body[i]))
                    i += 1
                # a blank line followed by another item of the same list keeps the list open
                if i + 1 < n and not body[i].strip() and re.match(r"^(- |\d+\. )", body[i + 1]) and (body[i + 1][0].isdigit() == ordered):
                    i += 1
                if sub:
                    out.append("%s  <li>" % p)
                    out.append("%s    <t>%s</t>" % (p, inline(item, ref_keys)))
                    out.append("%s    <ul>" % p)
                    for s in sub:
                        out.append("%s      <li>%s</li>" % (p, inline(s, ref_keys)))
                    out.append("%s    </ul>" % p)
                    out.append("%s  </li>" % p)
                else:
                    out.append("%s  <li>%s</li>" % (p, inline(item, ref_keys)))
            out.append("%s</%s>" % (p, tag))
            continue
        if ln.startswith(("{#tab-", "#")):
            raise Fail("unhandled line: %s" % ln[:60])
        para = [ln]
        i += 1
        while i < n and body[i].strip() and not body[i].startswith(("#", "|", "```", "- ", "    ")) and not re.match(r"^\d+\. ", body[i]):
            para.append(body[i])
            i += 1
        text = inline(" ".join(s.strip() for s in para), ref_keys)
        out.append(("      " if state["abstract"] else ind()) + "<t>%s</t>" % text)

    close_to(1)
    if state["where"] == "refs":
        out.append("      </references>")
        out.append("    </references>")
    out.append("  </back>")
    out.append("</rfc>")
    xml = "\n".join(out) + "\n"

    targets = re.findall(r'<xref target="([^"]+)"/>', xml)
    missing = sorted(set(t for t in targets if t not in anchors))
    dup = sorted(set(a for a in anchors if anchors.count(a) > 1))
    if missing:
        raise Fail("xref targets without an anchor: %s" % ", ".join(missing))
    if dup:
        raise Fail("anchors used twice: %s" % ", ".join(dup))
    uncited = sorted(k for k in pending_refs if k not in targets)
    return xml, dict(anchors=len(anchors), xrefs=len(targets), references=len(pending_refs), uncited=uncited)


def main() -> int:
    src = sys.argv[1] if len(sys.argv) > 1 else os.path.join(ROOT, "spec/draft-lmtlssss-liquidlight-00.md")
    dst = sys.argv[2] if len(sys.argv) > 2 else os.path.join(ROOT, "spec/draft-lmtlssss-liquidlight-00.xml")
    with open(src, encoding="utf-8") as fh:
        md = fh.read()
    bad = sorted(set(ch for ch in md if ord(ch) > 126 or (ord(ch) < 32 and ch not in "\n")))
    if bad:
        raise Fail("the draft contains characters outside printable ASCII: %r" % bad)
    try:
        xml, info = convert(md)
    except Fail as err:
        print("md_to_rfcxml: %s" % err)
        return 1
    with open(dst, "w", encoding="utf-8") as fh:
        fh.write(xml)
    print("wrote %s: %d anchors, %d cross-references (all resolve), %d references%s"
          % (os.path.relpath(dst, ROOT), info["anchors"], info["xrefs"], info["references"],
             ", uncited: " + ", ".join(info["uncited"]) if info["uncited"] else ", every reference is cited"))
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except Fail as err:
        print("md_to_rfcxml: %s" % err)
        raise SystemExit(1)

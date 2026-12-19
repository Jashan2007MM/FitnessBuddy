"""
Tiny DSL that writes Qt Designer .ui files.

The generated files are ordinary .ui XML: open them in Qt Designer, edit them and
save - the build only ever reads the .ui files, never this script. The script exists
so the layouts of 12 pages can be reviewed as ~40 lines each instead of ~500 lines
of XML.
"""
from xml.sax.saxutils import escape
import itertools

_ids = itertools.count(1)

# Promoted (custom) widgets: class -> (base class, header)
CUSTOM = {
    "Card": ("QFrame", "ui/components/Card.h"),
    "StatCard": ("QFrame", "ui/components/Card.h"),
    "EmptyState": ("QWidget", "ui/components/Card.h"),
    "ProgressRing": ("QWidget", "ui/components/ProgressRing.h"),
    "LineChart": ("QWidget", "ui/components/LineChart.h"),
    "BarChart": ("QWidget", "ui/components/BarChart.h"),
    "DonutChart": ("QWidget", "ui/components/DonutChart.h"),
    "BmiScale": ("QWidget", "ui/components/BmiScale.h"),
    "DateNavigator": ("QWidget", "ui/components/DateNavigator.h"),
    "ResponsiveGrid": ("QWidget", "ui/components/ResponsiveGrid.h"),
    "NavButton": ("QAbstractButton", "ui/components/NavButton.h"),
    "CheckCircle": ("QAbstractButton", "ui/components/CheckCircle.h"),
    "MonthCalendar": ("QWidget", "ui/components/MonthCalendar.h"),
}


class E(str):
    """enum value, e.g. E('Qt::AlignCenter')"""


class S(str):
    """flag set, e.g. S('Qt::AlignLeft|Qt::AlignTop')"""


class Sz:
    def __init__(self, w, h):
        self.w, self.h = w, h


class SP:
    def __init__(self, h, v, hs=0, vs=0):
        self.h, self.v, self.hs, self.vs = h, v, hs, vs


def _val(v):
    if isinstance(v, E):
        return f"<enum>{v}</enum>"
    if isinstance(v, S):
        return f"<set>{v}</set>"
    if isinstance(v, bool):
        return f"<bool>{'true' if v else 'false'}</bool>"
    if isinstance(v, int):
        return f"<number>{v}</number>"
    if isinstance(v, float):
        return f"<double>{v}</double>"
    if isinstance(v, Sz):
        return f"<size><width>{v.w}</width><height>{v.h}</height></size>"
    if isinstance(v, SP):
        return (f'<sizepolicy hsizetype="{v.h}" vsizetype="{v.v}"><horstretch>{v.hs}</horstretch>'
                f"<verstretch>{v.vs}</verstretch></sizepolicy>")
    return f"<string>{escape(str(v))}</string>"


def _prop(name, v, stdset=True):
    attr = "" if stdset else ' stdset="0"'
    return f'<property name="{name}"{attr}>{_val(v)}</property>'


class Spacer:
    def __init__(self, horizontal, size=(40, 20)):
        self.h, self.size = horizontal, size

    def xml(self):
        o = "Qt::Horizontal" if self.h else "Qt::Vertical"
        return (f'<spacer name="spacer{next(_ids)}"><property name="orientation"><enum>{o}</enum></property>'
                f'<property name="sizeHint" stdset="0"><size><width>{self.size[0]}</width>'
                f"<height>{self.size[1]}</height></size></property></spacer>")


def hspacer(w=40):
    return Spacer(True, (w, 20))


def vspacer(h=40):
    return Spacer(False, (20, h))


class Al:
    """item with alignment"""

    def __init__(self, item, alignment):
        self.item, self.alignment = item, alignment


class Layout:
    def __init__(self, cls, items, name=None, spacing=None, margins=None, attrs=None):
        self.cls, self.items = cls, list(items)
        self.name = name or f"layout{next(_ids)}"
        self.spacing, self.margins, self.attrs = spacing, margins, attrs or {}

    def xml(self):
        a = "".join(f' {k}="{v}"' for k, v in self.attrs.items())
        out = [f'<layout class="{self.cls}" name="{self.name}"{a}>']
        if self.spacing is not None:
            out.append(_prop("spacing", self.spacing))
        if self.margins is not None:
            l, t, r, b = self.margins
            out += [_prop("leftMargin", l), _prop("topMargin", t), _prop("rightMargin", r), _prop("bottomMargin", b)]
        for it in self.items:
            out.append(_item(it, self.cls == "QGridLayout"))
        out.append("</layout>")
        return "\n".join(out)


def _item(it, grid):
    row = col = rs = cs = None
    if grid:
        if len(it) == 3:
            row, col, it = it
            rs = cs = 1
        else:
            row, col, rs, cs, it = it
    align = None
    if isinstance(it, Al):
        align, it = it.alignment, it.item
    attrs = ""
    if grid:
        attrs += f' row="{row}" column="{col}"'
        if rs != 1:
            attrs += f' rowspan="{rs}"'
        if cs != 1:
            attrs += f' colspan="{cs}"'
    if align:
        attrs += f' alignment="{align}"'
    return f"<item{attrs}>{it.xml()}</item>"


def vbox(*items, name=None, spacing=8, margins=(0, 0, 0, 0), **attrs):
    return Layout("QVBoxLayout", items, name, spacing, margins, attrs)


def hbox(*items, name=None, spacing=8, margins=(0, 0, 0, 0), **attrs):
    return Layout("QHBoxLayout", items, name, spacing, margins, attrs)


def grid(items, name=None, spacing=12, margins=(0, 0, 0, 0), **attrs):
    return Layout("QGridLayout", items, name, spacing, margins, attrs)


class Widget:
    def __init__(self, cls, name, props, dyn, layout, children, items, attrs):
        self.cls, self.name = cls, name or f"{cls[0].lower()}{cls[1:]}{next(_ids)}"
        self.props, self.dyn, self.layout = props, dyn, layout
        self.children, self.items, self.attrs = children, items, attrs

    def xml(self):
        a = "".join(f' {k}="{v}"' for k, v in self.attrs.items())
        out = [f'<widget class="{self.cls}" name="{self.name}"{a}>']
        for k, v in self.props.items():
            out.append(_prop(k, v))
        for k, v in self.dyn.items():
            out.append(_prop(k, v, stdset=False))
        for text in self.items or []:
            out.append(f'<item><property name="text"><string>{escape(text)}</string></property></item>')
        if self.layout is not None:
            out.append(self.layout.xml())
        for c in self.children:
            out.append(c.xml())
        out.append("</widget>")
        return "\n".join(out)

    def used(self):
        s = {self.cls}
        for c in self.children:
            s |= c.used()
        if self.layout:
            s |= _used_in_layout(self.layout)
        return s


def _used_in_layout(layout):
    s = set()
    for it in layout.items:
        if isinstance(it, tuple):
            it = it[-1]
        if isinstance(it, Al):
            it = it.item
        if isinstance(it, Widget):
            s |= it.used()
        elif isinstance(it, Layout):
            s |= _used_in_layout(it)
    return s


def w(cls, name=None, layout=None, children=(), dyn=None, items=None, attrs=None, **props):
    return Widget(cls, name, props, dyn or {}, layout, list(children), items, attrs or {})


# ------------------------------------------------------------- shortcuts ---

def label(text, role=None, name=None, wrap=False, dyn=None, **props):
    dyn = dict(dyn or {})
    if role:
        dyn["role"] = role
    if wrap:
        props["wordWrap"] = True
    return w("QLabel", name, text=text, dyn=dyn, **props)


def button(text, name=None, variant=None, dyn=None, **props):
    dyn = dict(dyn or {})
    if variant:
        dyn["variant"] = variant
    return w("QPushButton", name, text=text, dyn=dyn, **props)


def scroll(name, layout):
    inner = w("QWidget", f"{name}Content", layout=layout)
    return w("QScrollArea", name, children=[inner], widgetResizable=True,
             frameShape=E("QFrame::NoFrame"), horizontalScrollBarPolicy=E("Qt::ScrollBarAlwaysOff"))


def stack(name, pages):
    return w("QStackedWidget", name, children=pages, currentIndex=0)


def form(name, root_layout, base="QWidget", size=(900, 640), **props):
    root = w(base, name, layout=root_layout, **props)
    used = sorted(root.used() & set(CUSTOM))
    cw = ""
    if used:
        cw = "<customwidgets>\n" + "\n".join(
            f"<customwidget><class>{c}</class><extends>{CUSTOM[c][0]}</extends>"
            f"<header>{CUSTOM[c][1]}</header><container>1</container></customwidget>"
            if c in ("Card", "ResponsiveGrid", "StatCard") else
            f"<customwidget><class>{c}</class><extends>{CUSTOM[c][0]}</extends>"
            f"<header>{CUSTOM[c][1]}</header></customwidget>" for c in used) + "\n</customwidgets>"
    geom = (f'<property name="geometry"><rect><x>0</x><y>0</y><width>{size[0]}</width>'
            f"<height>{size[1]}</height></rect></property>")
    body = root.xml().replace(f'name="{name}">', f'name="{name}">\n{geom}', 1)
    return (f'<?xml version="1.0" encoding="UTF-8"?>\n<ui version="4.0">\n <class>{name}</class>\n{body}\n'
            f" {cw}\n <resources/>\n <connections/>\n</ui>\n")


def write(path, text):
    with open(path, "w", encoding="utf-8") as f:
        f.write(text)

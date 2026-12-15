"""Guida A4 di una pagina al tasto AVANTI (SKIP) del PSN-Presepe.
Uso: python3 docs/guida_tasto_avanti.py [uscita.pdf]  (predefinito: docs/Guida_tasto_AVANTI.pdf)"""
import sys, os
from reportlab.lib.pagesizes import A4
from reportlab.lib import colors
from reportlab.lib.units import mm
from reportlab.lib.styles import ParagraphStyle
from reportlab.platypus import SimpleDocTemplate, Paragraph, Table, TableStyle, Spacer, KeepTogether

OUT = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(os.path.abspath(__file__)), "Guida_tasto_AVANTI.pdf")
INK = colors.HexColor("#1d2433"); MUTED = colors.HexColor("#5b6475"); ACC = colors.HexColor("#b5651d")
LINE = colors.HexColor("#d9dde5"); HEAD = colors.HexColor("#f3ece3"); SOFT = colors.HexColor("#f7f8fa")

st = lambda n, **k: ParagraphStyle(n, fontName=k.pop("f", "Helvetica"), fontSize=k.pop("s", 9.5), leading=k.pop("l", 12.5), textColor=k.pop("c", INK), **k)
H1 = st("h1", f="Helvetica-Bold", s=22, l=26)
SUB = st("sub", s=10.5, l=14, c=MUTED)
H2 = st("h2", f="Helvetica-Bold", s=12.5, l=16, c=ACC, spaceBefore=4)
B = st("b"); BB = st("bb", f="Helvetica-Bold"); SM = st("sm", s=8.5, l=11, c=MUTED)
CELL = st("cell", s=8.8, l=11.2); CELLB = st("cellb", f="Helvetica-Bold", s=8.8, l=11.2)
P = lambda t, s=B: Paragraph(t, s)

def tabella(righe, larghezze, testata=True):
    t = Table([[P(c, CELLB if (testata and i == 0) or j == 0 else CELL) for j, c in enumerate(r)] for i, r in enumerate(righe)],
              colWidths=larghezze)
    stile = [("GRID", (0, 0), (-1, -1), 0.6, LINE), ("VALIGN", (0, 0), (-1, -1), "TOP"),
             ("TOPPADDING", (0, 0), (-1, -1), 3), ("BOTTOMPADDING", (0, 0), (-1, -1), 4),
             ("LEFTPADDING", (0, 0), (-1, -1), 5), ("RIGHTPADDING", (0, 0), (-1, -1), 5)]
    if testata: stile.append(("BACKGROUND", (0, 0), (-1, 0), HEAD))
    for i in range(1 if testata else 0, len(righe), 2): stile.append(("BACKGROUND", (0, i), (-1, i), SOFT))
    t.setStyle(TableStyle(stile)); return t

W = A4[0] - 30 * mm
s = [P("Tasto AVANTI (SKIP)", H1), Spacer(1, 2),
     P("PSN-Presepe &middot; come funziona il pulsante su D23 / morsetto J_NEXT &middot; firmware Mega di dicembre 2026", SUB),
     Spacer(1, 8),
     P("<b>Breve</b> = premi e rilasci: l'azione avviene <b>al rilascio</b>. "
       "<b>Tenuto</b> = tieni premuto: l'azione avviene <b>appena scade il tempo</b>, e al rilascio non succede altro.", B),
     Spacer(1, 8),
     P("Cosa fa, stato per stato", H2),
     tabella([
         ["Stato del presepe", "Pressione breve", "Tenuto premuto"],
         ["<b>Spento / STOP</b><br/>(all'accensione con <i>partenza = pausa</i>, dopo uno STOP o a fine dei cicli)",
          "Avvia <b>2 cicli</b> dall'inizio del GIORNO, poi torna tutto spento.",
          "<b>5 s</b>: avvia il <b>ciclo continuo</b> con <b>3 lampi bianchi</b> e <b>spegnimento automatico dopo 2 ore</b>."],
         ["<b>2 cicli in corso</b>", "<b>STOP</b>: si spegne tutto.", "Nessun effetto speciale: al rilascio <b>STOP</b>."],
         ["<b>Ciclo continuo</b>", "<b>STOP</b>: si spegne tutto.",
          "<b>5 s</b>: <b>3 lampi bianchi</b> delle strisce, poi parte lo <b>spegnimento automatico dopo 2 ore</b>."],
         ["<b>Ciclo continuo con spegnimento a tempo</b>", "<b>STOP</b>: si spegne tutto.",
          "<b>5 s</b>: <b>+30 minuti</b> al tempo restante, con <b>2 lampi bianchi</b>. Si può ripetere."],
     ], [0.30 * W, 0.30 * W, 0.40 * W]),
     Spacer(1, 4),
     P("Vale anche con il ciclo in pausa. Durante il TEST delle uscite AVANTI non fa nulla; nella modalità colore ha le sue funzioni (cambia striscia, canale G).", SM),
     Spacer(1, 6),
     P("Come avviare", H2),
     tabella([
         ["2 cicli e poi spento", "AVANTI breve da spento"],
         ["Ciclo continuo per 2 ore", "AVANTI tenuto 5 s da spento (3 lampi bianchi), oppure START breve e poi AVANTI tenuto 5 s"],
         ["Ciclo continuo senza fine", "START breve da spento"],
         ["Altri 30 minuti", "con le 2 ore attive, rilascia e tieni premuto di nuovo AVANTI per 5 s (2 lampi bianchi)"],
     ], [0.30 * W, 0.70 * W], testata=False),
     Spacer(1, 6),
     P("Cosa si vede", H2),
     tabella([
         ["Segnale", "Significato"],
         ["3 lampi bianchi (1 s accese, 0,5 s spente) + bip", "Spegnimento automatico attivato: STOP fra 2 ore, contate dalla fine dei lampi."],
         ["2 lampi bianchi + bip", "Aggiunti 30 minuti allo spegnimento automatico."],
         ["Display: popup <b>2 ORE</b> / <i>Spegnimento a tempo</i>", "Durante i 3 lampi di attivazione."],
         ["Display: popup <b>+30 MIN</b>", "Durante i 2 lampi di aggiunta."],
         ["Display in alto a destra: <b>OFF 1:47</b>", "Tempo che manca allo STOP automatico (ore:minuti). Nell'ultimo minuto: <b>OFF 0:42s</b>."],
         ["Display in alto a destra: <b>CICLO 1/2</b>, <b>CICLO 2/2</b>", "Sono in corso i 2 cicli avviati con AVANTI breve."],
         ["Angolo in alto a destra vuoto", "Ciclo continuo senza spegnimento a tempo: va avanti finché non lo fermi."],
     ], [0.42 * W, 0.58 * W]),
     Spacer(1, 6),
     KeepTogether([P("Da sapere", H2),
     P("&bull; <b>STOP spegne tutto</b>: relè (anche Luci fisse e quelli forzati), strisce, stelle e cometa. Si riparte con START breve (ciclo continuo) o con AVANTI.", B), Spacer(1, 2),
     P("&bull; Allo STOP, se Luci fisse (Grp_02_01) era acceso, il relè viene riacceso e rispento 3 volte a 2 s di distanza per sbloccarlo: è normale, finisce spento.", B), Spacer(1, 2),
     P("&bull; Lo spegnimento a tempo si <b>annulla</b> con uno STOP o con un nuovo avvio. Le 2 ore scorrono anche se il ciclo è in pausa.", B), Spacer(1, 2),
     P("&bull; Nella schermata di pausa il tempo restante non è mostrato, ma il conto continua.", B), Spacer(1, 2),
     P("&bull; Il <b>salto alla fase successiva</b> non è più sul pulsante: si fa dalla pagina web.", B), Spacer(1, 2),
     P("&bull; START: breve = pausa / ripresa (da spento: ciclo continuo); tenuto 2 s = STOP.", B)]),
]
SimpleDocTemplate(OUT, pagesize=A4, leftMargin=15 * mm, rightMargin=15 * mm, topMargin=12 * mm, bottomMargin=10 * mm,
                  title="Tasto AVANTI (SKIP) - PSN-Presepe", author="PSN-Presepe").build(s)
print(OUT)

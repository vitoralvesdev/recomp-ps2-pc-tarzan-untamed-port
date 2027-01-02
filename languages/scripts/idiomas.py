"""Textos do Tarzan Untamed (BINARY/BIG/LOC/ETF.000 + ETF.FAT). A aplicacao no jogo e feita em src/host/language.cpp.

  python -I idiomas.py extrair  <pasta-extraida-da-ISO> todas.tsv      (codigo<TAB>frase em ingles)
  python -I idiomas.py conferir <pasta-extraida-da-ISO> <traducao.tsv>
"""
import re
import struct
import sys

MAGIC = 0xDEADBABE


def lzo1x_decompress(src):
    out = bytearray()
    ip = 0

    def run(base):
        nonlocal ip
        n = 0
        while src[ip] == 0:
            n += 255
            ip += 1
        n += base + src[ip]
        ip += 1
        return n

    def literals(n):
        nonlocal ip
        out.extend(src[ip:ip + n])
        ip += n

    def copy(distance, length):
        for _ in range(length):
            out.append(out[-distance])

    state = 0
    if src[ip] > 17:
        n = src[ip] - 17
        ip += 1
        literals(n)
        state = n if n < 4 else 4
    while True:
        t = src[ip]
        ip += 1
        if t < 16:
            if state == 0:
                literals((t if t else run(15)) + 3)
                state = 4
                continue
            if state < 4:
                distance, length = 1 + (t >> 2) + (src[ip] << 2), 2
            else:
                distance, length = 2049 + (t >> 2) + (src[ip] << 2), 3
            ip += 1
            state = t & 3
        elif t >= 64:
            distance = 1 + ((t >> 2) & 7) + (src[ip] << 3)
            length = (t >> 5) + 1
            ip += 1
            state = t & 3
        else:
            if t >= 32:
                length = (t & 31 or run(31)) + 2
            else:
                length = (t & 7 or run(7)) + 2
            low = src[ip] | (src[ip + 1] << 8)
            ip += 2
            state = low & 3
            if t >= 32:
                distance = 1 + (low >> 2)
            else:
                distance = ((t & 8) << 11) + (low >> 2)
                if distance == 0:
                    return bytes(out)
                distance += 0x4000
        copy(distance, length)
        literals(state)


def entries(fat):
    """(nome, posicao no FAT dos campos, deslocamento no .000, tamanho, tamanho comprimido)."""
    for m in re.finditer(rb'/gamedata/[^\0]*\0', fat):
        name = m.group()[:-1].decode('latin-1')
        if name.endswith('/'):
            continue
        at = m.start() - 24
        offset, size, packed = struct.unpack_from('<III', fat, at)
        yield name, at, offset, size, packed


def blocks(data, offset, size):
    """Blocos de um arquivo: (flags, conteudo). Cabecalho: tamanho, tamanho comprimido, marca e um byte de flags
    (bit 0 = comprimido), lido por BF_ReadBlock (0x475740)."""
    total = 0
    while total < size:
        plain, packed, magic, flags = struct.unpack_from('<IIIB', data, offset)
        assert magic == MAGIC, hex(magic)
        offset += 13
        if flags & 1:
            body = lzo1x_decompress(data[offset:offset + packed])
            offset += packed
        else:
            body = data[offset:offset + plain]
            offset += plain
        assert len(body) == plain
        total += plain
        yield flags, body
    assert total == size


def strings(content):
    """Frases de um .etf: cabecalho de 26 bytes e, por frase, tamanho em bytes + UTF-16LE terminado em zero.
    Devolve (cabecalho, frases, resto)."""
    count = struct.unpack_from('<I', content, 16)[0]
    at = 26
    out = []
    for _ in range(count):
        size = struct.unpack_from('<I', content, at)[0]
        text = content[at + 4:at + 4 + size].decode('utf-16-le')
        assert text.endswith('\0'), repr(text)
        out.append(text[:-1])
        at += 4 + size
    return content[:26], out, content[at:]


def code(text):
    """FNV-1a 64 da frase em UTF-8: identifica a original sem copia-la para o repositorio."""
    value = 0xcbf29ce484222325
    for byte in text.encode('utf-8'):
        value = ((value ^ byte) * 0x100000001b3) & (2**64 - 1)
    return f'{value:016x}'


def english(disc):
    base = disc + '/GAMEDATA/BINARY/BIG/LOC/ETF.'
    with open(base + 'FAT', 'rb') as f, open(base + '000', 'rb') as g:
        fat, data = f.read(), g.read()
    found = {}
    for name, _, offset, size, _ in entries(fat):
        if '/english/' in name and not name.endswith('/sndos.etf'):
            for text in strings(b''.join(body for _, body in blocks(data, offset, size)))[1]:
                found.setdefault(code(text), text)
    return found


def visible(text):
    return ''.join(c if c.isprintable() else f'{{{ord(c):02X}}}' for c in text)


def main(args):
    if len(args) != 3 or args[0] not in ('extrair', 'conferir'):
        sys.exit(__doc__)
    originals = english(args[1])
    if args[0] == 'extrair':
        with open(args[2], 'w', encoding='utf-8', newline='\n') as out:
            out.writelines(f'{key}\t{visible(text)}\n' for key, text in originals.items())
        print(len(originals), 'frases')
        return
    done, problems = set(), 0
    for number, line in enumerate(open(args[2], encoding='utf-8'), 1):
        line = line.rstrip('\r\n')
        if not line or line.startswith('#'):
            continue
        key, _, translation = line.partition('\t')
        if key not in originals:
            print(f'linha {number}: codigo que o disco nao tem')
            problems += 1
            continue
        done.add(key)
        marks = lambda text: sorted(re.findall(r'\\v[0-9A-F]{6}|\\D', text) + re.findall(r'\{..\}', visible(text)))
        if marks(originals[key]) != marks(translation):
            print(f'linha {number}: marcas do jogo diferentes da original: {visible(originals[key])}')
            problems += 1
    print(f'{len(done)} de {len(originals)} frases traduzidas, {problems} problema(s)')


if __name__ == '__main__':
    main(sys.argv[1:])

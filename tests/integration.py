#!/usr/bin/env python3
"""Integrační testy příkazů, perzistence a skutečných řetězců v obrazu FAT."""
import hashlib
import os
import pathlib
import struct
import subprocess
import sys
import tempfile
import unittest

binary_path = 'build/fatfs'
if len(sys.argv) > 1:
    binary_path = sys.argv.pop(1)
BINARY = pathlib.Path(binary_path).resolve()
FREE = 0xffffffff
END = 0xfffffffe


class FilesystemTest(unittest.TestCase):
    """Každý scénář pracuje s vlastním dočasným obrazem a skutečnou binárkou."""
    def setUp(self):
        """Připraví izolovaný adresář a cestu k dosud neexistujícímu obrazu."""
        self.temp = tempfile.TemporaryDirectory(prefix='zos-fat-')
        self.root = pathlib.Path(self.temp.name)
        self.image = self.root / 'disk.img'

    def tearDown(self):
        """Odstraní obraz i hostitelské soubory vytvořené jedním scénářem."""
        self.temp.cleanup()

    def run_fs(self, *commands):
        """Spustí novou relaci nad stejným obrazem a vrátí její textový výstup."""
        result = subprocess.run([str(BINARY), str(self.image)],
                                input=('\n'.join(commands) + '\n').encode(),
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertEqual(result.stderr, b'')
        return result.stdout.decode()

    def host_file(self, name='source.bin', data=b'hello\n'):
        """Vytvoří hostitelský zdroj se zadanými přesnými bajty."""
        path = self.root / name
        path.write_bytes(data)
        return path

    def assert_healthy(self):
        """Nezávisle ověří vlastnictví clusterů a délky souborů bez ladicího příkazu."""
        raw = self.image.read_bytes()
        count = struct.unpack_from('<I', raw, 24)[0]
        offset = struct.unpack_from('<Q', raw, 32)[0]
        table = struct.unpack_from(f'<{count}I', raw, 64)
        pending = [(True, 0, 0)]
        used = set()
        while pending:
            directory, first, size = pending.pop()
            chain = []
            cluster = first
            while cluster != END:
                self.assertLess(cluster, count)
                self.assertNotIn(cluster, used)
                used.add(cluster)
                chain.append(cluster)
                cluster = table[cluster]
            if not directory:
                self.assertEqual(len(chain), (size + 4095) // 4096)
                continue
            self.assertTrue(chain)
            self.assertEqual(size, 0)
            for cluster in chain:
                for slot in range(offset + cluster * 4096, offset + (cluster + 1) * 4096, 32):
                    if raw[slot] != 0:
                        first, size = struct.unpack_from('<IQ', raw, slot + 16)
                        pending.append((raw[slot + 12] == 2, first, size))
        allocated = {index for index, value in enumerate(table) if value != FREE}
        self.assertEqual(used, allocated)

    def test_requires_format_and_validates_syntax(self):
        """Ověří odmítnutí práce bez formátu a chybných příkazů i velikostí."""
        output = self.run_fs('pwd', 'mkdir a', 'load nowhere', 'unknown', 'cp a',
                             'format -1MB', 'format 601MB', 'format 10GB',
                             'format 99999999999999999999MB', 'exit')
        self.assertEqual(output.splitlines(), ['NOT FORMATTED'] * 3 +
                         ['INVALID COMMAND', 'INVALID ARGUMENTS'] +
                         ['INVALID SIZE: expected 1MB..600MB'] * 4)
        self.assertFalse(self.image.exists())

    def test_line_endings_blank_lines_and_final_line_without_newline(self):
        """Ověří CRLF, prázdné řádky a poslední příkaz bez ukončovacího LF."""
        result = subprocess.run([str(BINARY), str(self.image)],
                                input=b'format 1MB\r\n\r\nmkdir a\r\ncd a\npwd',
                                stdout=subprocess.PIPE, stderr=subprocess.PIPE, timeout=30)
        self.assertEqual(result.returncode, 0, result.stderr.decode())
        self.assertEqual(result.stdout, b'OK\nOK\nOK\n/a\n')
        self.assertEqual(result.stderr, b'')
        self.assert_healthy()

    def test_only_login_extension_is_exposed(self):
        """Ověří, že rozhraní neobsahuje individuální příkazy jiných loginů."""
        self.assertEqual(self.run_fs('format 1MB', 'xcp a b c', 'short a', 'check', 'bug a'),
                         'OK\n' + 'INVALID COMMAND\n' * 4)
        self.assert_healthy()

    def test_paths_types_and_collisions(self):
        """Ověří cesty, tečky, typové chyby, kolize a ochranu kořene."""
        source = self.host_file()
        output = self.run_fs('format 10MB', 'mkdir a', 'mkdir /a/b', 'cd a/b',
                             'pwd', 'cd .././..', 'pwd', 'mkdir /a/b',
                             'mkdir missing/x', f'incp {source} a/f.txt',
                             'cat a', 'cd a/f.txt', 'rm a', 'rmdir a/f.txt',
                             'rmdir a', 'cp a/f.txt a/f.txt', 'mv a/f.txt a/b',
                             'cd /missing/../a', 'cd /a/f.txt/..', 'rmdir /')
        self.assertEqual(output.splitlines(), [
            'OK', 'OK', 'OK', 'OK', '/a/b', 'OK', '/', 'EXIST', 'PATH NOT FOUND',
            'OK', 'FILE NOT FOUND: expected file', 'PATH NOT FOUND',
            'FILE NOT FOUND: expected file', 'PATH NOT FOUND: expected directory',
            'NOT EMPTY', 'EXIST', 'EXIST', 'PATH NOT FOUND', 'PATH NOT FOUND',
            'CANNOT REMOVE ROOT'])
        self.assert_healthy()

    def test_mkdir_ignores_trailing_slashes(self):
        """Ověří, že mkdir přijme koncové lomítko, ale soubor jím dál nelze cílit."""
        source = self.host_file()
        output = self.run_fs('format 1MB', 'mkdir a/', 'mkdir a/b//', 'ls', 'ls a',
                             'mkdir a/', 'mkdir /', 'mkdir //', f'incp {source} x/')
        self.assertEqual(output.splitlines(), [
            'OK', 'OK', 'OK', 'DIR: a', 'DIR: b', 'EXIST', 'EXIST', 'EXIST',
            'PATH NOT FOUND'])
        self.assert_healthy()

    def test_missing_source_paths_report_file_not_found(self):
        """Ověří převod chybějící části cesty na FILE NOT FOUND u zdrojů příkazů."""
        out = self.root / 'out.bin'
        output = self.run_fs('format 1MB', 'mkdir a', 'cat nic', 'cat nic/x',
                             'info nic', 'info /nic/..', 'info a/nic', 'rm a/nic/x',
                             'cp nic b', 'mv nic b', f'outcp nic {out}', 'defrag nic',
                             'info a/.')
        self.assertEqual(output.splitlines(),
                         ['OK', 'OK'] + ['FILE NOT FOUND'] * 10 + ['a - dir - cluster - 1'])
        self.assertFalse(out.exists())
        self.assert_healthy()

    def test_binary_copy_move_export_and_restart(self):
        """Ověří přesnou kopii dat, přesuny a jejich zachování mezi procesy."""
        data = bytes(range(256)) * 65 + b'\x00tail'
        source = self.host_file('host file.bin', data)
        out = self.root / 'output.bin'
        self.assertEqual(self.run_fs('format 10MB', 'mkdir a', 'mkdir b',
                                    f'incp "{source}" /a/ABCDEFGH.XYZ',
                                    'cp a/ABCDEFGH.XYZ b/copy.bin',
                                    'mv b/copy.bin b/new.bin', 'mv b/new.bin a/move.bin',
                                    'rm a/ABCDEFGH.XYZ', 'exit'), 'OK\n' * 8)
        output = self.run_fs('pwd', 'ls /a', 'info a/move.bin', f'outcp a/move.bin {out}')
        self.assertIn('/\nFILE: move.bin\nmove.bin - file - velikost: 16645B - ', output)
        self.assertEqual(out.read_bytes(), data)
        self.assertEqual(self.run_fs('rm a/move.bin', 'rmdir a', 'rmdir b', 'ls'), 'OK\n' * 3)
        self.assert_healthy()

    def test_invalid_inputs_do_not_mutate(self):
        """Ověří 12bajtový název a nezměněný obraz po odmítnutí neplatných vstupů."""
        source = self.host_file()
        self.run_fs('format 1MB', f'incp {source} ABCDEFGH.XYZ')
        raw = self.image.read_bytes()
        offset = struct.unpack_from('<Q', raw, 32)[0]
        self.assertEqual(raw[offset:offset + 12], b'ABCDEFGHXYZ\0')
        before = hashlib.sha256(raw).digest()
        output = self.run_fs('mkdir toolongxx', 'mkdir abc.abcd', 'mkdir a.',
                             'mkdir .abc', 'mkdir a.b.c', 'mkdir "a b"',
                             'mkdir a:b', 'mkdir á', 'mkdir "unterminated',
                             'mkdir ""', 'mkdir a\x00b', 'x' * 9000,
                             'mkdir a extra', 'cat /ABCDEFGH.XYZ/child')
        self.assertNotIn('\nOK\n', '\n' + output)
        self.assertEqual(hashlib.sha256(self.image.read_bytes()).digest(), before)
        self.assert_healthy()

    def test_empty_files_and_cluster_boundaries(self):
        """Ověří prázdný soubor a délky těsně kolem hranic clusterů."""
        self.run_fs('format 1MB')
        for size in (0, 1, 4095, 4096, 4097, 5000, 8192):
            data = bytes(i % 251 for i in range(size))
            source = self.host_file(data=data)
            target = self.root / f'out{size}'
            self.assertEqual(self.run_fs(f'incp {source} f{size}', f'cp f{size} c{size}',
                                        f'rm f{size}', f'outcp c{size} {target}'), 'OK\n' * 4)
            self.assertEqual(target.read_bytes(), data)
        self.assert_healthy()

    def test_cat_preserves_exact_bytes(self):
        """Ověří binární výpis bez přidaných či ztracených bajtů."""
        data = b'first\nsecond\x00last'
        source = self.host_file(data=data)
        self.run_fs('format 1MB', f'incp {source} file')
        result = subprocess.run([str(BINARY), str(self.image)], input=b'cat file\nexit\n',
                                stdout=subprocess.PIPE, check=True, timeout=10)
        self.assertEqual(result.stdout, data)

    def test_directory_growth_and_release(self):
        """Ověří růst adresáře přes více clusterů i jejich úplné uvolnění."""
        commands = ['format 10MB', 'mkdir a']
        commands += [f'mkdir /a/d{i}' for i in range(260)]
        self.assertEqual(self.run_fs(*commands), 'OK\n' * 262)
        output = self.run_fs('info a', 'ls a')
        self.assertRegex(output.splitlines()[0], r'a - dir - cluster - \d+,\d+,\d+')
        self.assertEqual(output.count('DIR: '), 260)
        self.assert_healthy()
        self.assertEqual(self.run_fs(*[f'rmdir a/d{i}' for i in range(260)], 'rmdir a'),
                         'OK\n' * 261)
        self.assert_healthy()
        raw = self.image.read_bytes()
        count = struct.unpack_from('<I', raw, 24)[0]
        table = struct.unpack_from(f'<{count}I', raw, 64)
        self.assertEqual(table[0], END)
        self.assertTrue(all(value == FREE for value in table[1:]))

    def test_full_disk_no_partial_mutations_and_reuse(self):
        """Ověří odmítnutí alokace na plném disku, přejmenování a opětovné využití místa."""
        self.run_fs('format 1MB')
        count = struct.unpack_from('<I', self.image.read_bytes(), 24)[0]
        source = self.host_file(data=b'x' * ((count - 1) * 4096))
        self.assertEqual(self.run_fs(f'incp {source} full'), 'OK\n')
        before = self.image.read_bytes()
        self.assertEqual(self.run_fs('mkdir a', 'cp full copy'), 'NOT ENOUGH SPACE\n' * 2)
        self.assertEqual(self.image.read_bytes(), before)
        self.assertEqual(self.run_fs('mv full renamed', 'rm renamed', 'mkdir a'), 'OK\n' * 3)
        self.assert_healthy()

    def test_directory_expansion_capacity_preflight(self):
        """Ověří započtení dalšího adresářového clusteru do kontroly kapacity."""
        empty = self.host_file(data=b'')
        self.run_fs('format 1MB', *[f'incp {empty} f{i}' for i in range(127)])
        count = struct.unpack_from('<I', self.image.read_bytes(), 24)[0]
        full = self.host_file('full.bin', b'x' * ((count - 1) * 4096))
        self.assertEqual(self.run_fs(f'incp {full} full'), 'OK\n')
        before = self.image.read_bytes()
        self.assertEqual(self.run_fs(f'incp {empty} extra'), 'NOT ENOUGH SPACE\n')
        self.assertEqual(self.image.read_bytes(), before)
        self.assert_healthy()

    def test_defrag_fragmented_file_preserves_contents(self):
        """Ověří souvislost výsledného řetězce a zachování obsahu po defragmentaci."""
        one = self.host_file('one.bin', b'x' * 4096)
        data = bytes(range(256)) * 48
        three = self.host_file('three.bin', data)
        self.run_fs('format 1MB', f'incp {one} a', f'incp {one} b',
                    f'incp {one} c', f'incp {one} d', 'rm a', 'rm c',
                    f'incp {three} large')
        output = self.run_fs('info large', 'defrag large', 'info large')
        lines = output.splitlines()
        self.assertTrue(lines[0].endswith('1,3,5'), output)
        clusters = [int(x) for x in lines[2].rsplit(' - ', 1)[1].split(',')]
        self.assertEqual(clusters, list(range(clusters[0], clusters[0] + 3)))
        target = self.root / 'defragged'
        self.assertEqual(self.run_fs(f'outcp large {target}'), 'OK\n')
        self.assertEqual(target.read_bytes(), data)
        self.assert_healthy()

    def test_defrag_can_overlap_original_clusters(self):
        """Ověří přesun do rozsahu, který částečně používá původní clustery souboru."""
        one = self.host_file('one.bin', b'a' * 4096)
        two = self.host_file('two.bin', b'b' * 8192)
        self.run_fs('format 1MB', f'incp {one} a', f'incp {one} b', f'incp {one} c',
                    'rm a', 'rm c', f'incp {two} file', 'rm b')
        self.assertIn('1,3', self.run_fs('info file'))
        self.assertEqual(self.run_fs('defrag file', 'info file'),
                         'OK\nfile - file - velikost: 8192B - 1,2\n')
        out = self.root / 'out'
        self.run_fs(f'outcp file {out}')
        self.assertEqual(out.read_bytes(), b'b' * 8192)
        self.assert_healthy()

    def test_defrag_without_available_range_does_not_mutate(self):
        """Ověří odmítnutí přesunu bez souvislého místa ještě před změnou obrazu."""
        self.run_fs('format 1MB')
        count = struct.unpack_from('<I', self.image.read_bytes(), 24)[0]
        one = self.host_file('one.bin', b'a' * 4096)
        two = self.host_file('two.bin', b'b' * 8192)
        rest = self.host_file('rest.bin', b'c' * ((count - 5) * 4096))
        self.run_fs(f'incp {one} a', f'incp {one} b', f'incp {one} c', f'incp {one} d',
                    f'incp {rest} rest', 'rm a', 'rm c', f'incp {two} file')
        before = self.image.read_bytes()
        self.assertEqual(self.run_fs('defrag file'), 'NOT ENOUGH CONTIGUOUS SPACE\n')
        self.assertEqual(self.image.read_bytes(), before)
        self.assert_healthy()

    def test_defrag_empty_and_contiguous_files(self):
        """Ověří, že defragmentace již vhodně uložených souborů nemění obraz."""
        empty = self.host_file('empty.bin', b'')
        source = self.host_file(data=b'x' * 8193)
        self.run_fs('format 1MB', f'incp {empty} empty', f'incp {source} file')
        before = self.image.read_bytes()
        self.assertEqual(self.run_fs('defrag empty', 'defrag file'), 'OK\nOK\n')
        self.assertEqual(self.image.read_bytes(), before)
        self.assert_healthy()

    def test_load_continues_after_errors_and_exit_stops(self):
        """Ověří pokračování skriptu po chybě, limit vnoření a význam exit."""
        script = self.root / 'script with spaces.txt'
        script.write_text('mkdir a\ncat missing\nmkdir b\ncd b\npwd\n')
        self.assertEqual(self.run_fs('format 1MB', f'load "{script}"', 'ls /'),
                         'OK\nOK\nFILE NOT FOUND\nOK\nOK\n/b\nOK\nDIR: a\nDIR: b\n')
        script.write_text(f'load "{script}"\n')
        self.assertIn('LOAD LIMIT', self.run_fs(f'load "{script}"', 'pwd'))
        script.write_text('exit\nmkdir unexpected\n')
        self.assertEqual(self.run_fs(f'load "{script}"', 'mkdir unexpected'), '')
        self.assertEqual(self.run_fs('ls'), 'DIR: a\nDIR: b\n')
        self.assert_healthy()

    def test_host_targets_and_image_protection(self):
        """Ověří cílové kolize a ochranu obrazu včetně pevných a symbolických odkazů."""
        source = self.host_file()
        self.run_fs('format 1MB', f'incp {source} a')
        before = self.image.read_bytes()
        alias = self.root / 'alias'
        os.link(self.image, alias)
        sym = self.root / 'sym'
        sym.symlink_to(self.image)
        output = self.run_fs(f'outcp a {self.image}', f'outcp a {alias}',
                             f'outcp a {sym}', f'incp {self.image} b', f'load {self.image}',
                             f'outcp a {source}', f'outcp a {self.root}/missing/file',
                             f'incp {self.root} dir', f'load {self.root}')
        self.assertEqual(output.splitlines(), ['INVALID TARGET: filesystem image'] * 3 +
                         ['INVALID SOURCE: filesystem image'] * 2 +
                         ['EXIST', 'PATH NOT FOUND', 'FILE NOT FOUND', 'FILE NOT FOUND'])
        self.assertEqual(self.image.read_bytes(), before)
        self.assertEqual(source.read_bytes(), b'hello\n')

    def test_current_directory_and_reformat(self):
        """Ověří ochranu používaného adresáře a návrat do kořene po formátu i restartu."""
        self.assertEqual(self.run_fs('format 1MB', 'mkdir a', 'cd a', 'rmdir .',
                                    'pwd', 'format 2MB', 'pwd', 'ls'),
                         'OK\nOK\nOK\nDIRECTORY IN USE\n/a\nOK\n/\n')
        self.assertEqual(self.image.stat().st_size, 2000000)
        self.assertEqual(self.run_fs('pwd'), '/\n')
        self.assert_healthy()

    def test_bad_geometry_and_truncated_image(self):
        """Ověří bezpečné odmítnutí nerozpoznané hlavičky a zkráceného obrazu."""
        self.image.write_bytes(b'not a filesystem')
        self.assertEqual(self.run_fs('pwd', 'format 1MB', 'pwd'), 'NOT FORMATTED\nOK\n/\n')
        raw = bytearray(self.image.read_bytes())
        struct.pack_into('<I', raw, 24, 0xffffffff)
        self.image.write_bytes(raw)
        self.assertEqual(self.run_fs('pwd'), 'NOT FORMATTED\n')
        self.run_fs('format 1MB')
        self.image.write_bytes(self.image.read_bytes()[:500])
        self.assertEqual(self.run_fs('pwd'), 'NOT FORMATTED\n')

    def test_mount_rejects_corrupted_chains_and_entries(self):
        """Ověří odmítnutí obrazů s ručně poškozenou FAT, velikostí nebo položkou."""
        source = self.host_file(data=b'x' * 4096)
        self.run_fs('format 1MB', f'incp {source} a', f'incp {source} b')
        original = self.image.read_bytes()
        offset = struct.unpack_from('<Q', original, 32)[0]
        first = struct.unpack_from('<I', original, offset + 16)[0]
        corruptions = [
            (64 + first * 4, '<I', first, 'FAT cycle'),
            (64 + first * 4, '<I', FREE, 'chain references free cluster'),
            (64 + first * 4, '<I', 0xfffffff0, 'invalid cluster'),
            (offset + 32 + 16, '<I', first, 'shared by multiple entries'),
            (offset + 20, '<Q', 8192, 'file size does not match'),
            (offset + 11, '<B', 1, 'invalid directory entry'),
            (64 + first * 4, '<I', END, None),
        ]
        for position, encoding, value, message in corruptions:
            raw = bytearray(original)
            struct.pack_into(encoding, raw, position, value)
            self.image.write_bytes(raw)
            output = self.run_fs('ls')
            if message:
                self.assertIn(message, output)
                self.assertIn('FS CORRUPTED', output)
                self.assertEqual(self.image.read_bytes(), raw)
            else:
                self.assertEqual(output, 'FILE: a\nFILE: b\n')
        self.assertEqual(self.run_fs('format 1MB', 'pwd'), 'OK\n/\n')
        self.assert_healthy()

    def test_maximum_format_size(self):
        """Ověří vytvoření a opětovné připojení obrazu o maximální podporované velikosti."""
        self.assertEqual(self.run_fs('format 600MB', 'mkdir a'), 'OK\n' * 2)
        self.assertEqual(self.image.stat().st_size, 600000000)
        self.assertEqual(self.run_fs('ls'), 'DIR: a\n')


if __name__ == '__main__':
    unittest.main(verbosity=2)

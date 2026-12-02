"""Run the real MASM executable. Test-only dependencies: Python 3 + Pillow."""
from contextlib import contextmanager
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile

from PIL import Image, ImageChops, ImageMath, ImageOps

ROOT = Path(__file__).resolve().parent


@contextmanager
def test_app():
    with tempfile.TemporaryDirectory(prefix='masm-image-') as temp:
        base = Path(temp)
        app = base / '앱 폴더'
        app.mkdir()
        for name in ('ImageConverter.exe', 'compare.html'):
            shutil.copy2(ROOT / name, app / name)
        yield base, app


def run(app, path, cwd=None, relative=False):
    path = Path(path)
    argument = str(path.relative_to(cwd)) if relative else str(path)
    process = subprocess.run([str(app / 'ImageConverter.exe'), argument, '--no-open'],
                             cwd=cwd or app, capture_output=True, timeout=30)
    return process


def result_folder(app, process):
    text = process.stdout.decode('ascii')
    assert process.returncode == 0, text
    assert text.count('Saved:') == 3, text
    return app / text.split('RESULT: ')[1].splitlines()[0]


def pattern(width=7, height=5):
    image = Image.new('RGB', (width, height))
    image.putdata([((x * 53 + y * 71) % 256,
                    (x * 97 + y * 17 + 128) % 256,
                    (x * 31 + y * 113 + 255) % 256)
                   for y in range(height) for x in range(width)])
    return image


def expected_input(path):
    with Image.open(path) as opened:
        image = ImageOps.exif_transpose(opened).convert('RGBA')
    white = Image.new('RGBA', image.size, 'white')
    return Image.alpha_composite(white, image).convert('RGB')


def check_results(folder, reference=None, tolerance=0):
    with Image.open(folder / 'original.bmp') as opened:
        baseline = opened.convert('RGB')
    if reference is not None:
        assert baseline.size == reference.size
        difference = ImageChops.difference(baseline, reference)
        assert max(high for low, high in difference.getextrema()) <= tolerance
    r, g, b = (channel.convert('I') for channel in baseline.split())
    gray = ImageMath.lambda_eval(lambda a: (a['r'] + a['g'] + a['b']) / 3,
                                 r=r, g=g, b=b).convert('L')
    expected = {'gray': Image.merge('RGB', (gray, gray, gray)),
                'negative': ImageOps.invert(baseline),
                'mirror': ImageOps.mirror(baseline)}
    original = (folder / 'original.bmp').read_bytes()
    width, height = struct.unpack_from('<ii', original, 18)
    stride = (width * 3 + 3) & ~3
    assert height < 0 and original[:2] == b'BM'
    for effect, expected_image in expected.items():
        file = folder / f'{effect}.bmp'
        with Image.open(file) as opened:
            assert opened.convert('RGB').tobytes() == expected_image.tobytes(), effect
        data = file.read_bytes()
        assert data[:54] == original[:54], effect
        for row in range(abs(height)):
            start = 54 + row * stride + width * 3
            end = 54 + (row + 1) * stride
            assert data[start:end] == original[start:end], effect
    assert (folder / 'compare.html').is_file()


def check_file(path, tolerance=0):
    original_hash = hashlib.sha256(path.read_bytes()).digest()
    # CMYK-to-RGB color management differs between Windows and Pillow.
    # For that codec case, verify MASM effects against Windows' decoded RGB.
    reference = expected_input(path) if tolerance is not None else None
    with test_app() as (base, app):
        process = run(app, path)
        folder = result_folder(app, process)
        try:
            check_results(folder, reference, tolerance)
        except AssertionError as error:
            raise AssertionError(f'{path.name}: {error}') from error
    assert hashlib.sha256(path.read_bytes()).digest() == original_hash


def main():
    count = 0
    with tempfile.TemporaryDirectory(prefix='masm-image-fixtures-') as temp:
        fixtures = Path(temp)
        for width in (1, 2, 3, 4, 5, 7):
            path = fixtures / f'width-{width}.png'
            pattern(width).save(path)
            check_file(path)
            count += 1
        for format_, extension in (('JPEG', 'jpg'), ('PNG', 'png'), ('BMP', 'bmp'),
                                   ('GIF', 'gif'), ('TIFF', 'tiff')):
            path = fixtures / ('한글 사진 공백.' + extension)
            pattern().save(path, format=format_)
            check_file(path, tolerance=3 if format_ == 'JPEG' else 0)
            count += 1
        # RGBA and palette transparency flatten on white before MASM effects.
        rgba = pattern().convert('RGBA')
        rgba.putalpha(Image.frombytes('L', rgba.size,
                                     bytes((i * 47) % 256 for i in range(35))))
        path = fixtures / 'alpha.png'
        rgba.save(path)
        check_file(path, tolerance=1)
        count += 1
        path = fixtures / 'gray.png'
        pattern().convert('L').save(path)
        check_file(path)
        count += 1
        path = fixtures / 'palette.png'
        palette = pattern().quantize(colors=8)
        palette.save(path, transparency=0)
        check_file(path, tolerance=1)
        count += 1
        path = fixtures / 'animated.gif'
        pattern().save(path, save_all=True, append_images=[Image.new('RGB', (7, 5), 'red')],
                       duration=100, loop=0)
        check_file(path)
        count += 1
        for mode, extension, format_ in (('P', 'bmp', 'BMP'), ('1', 'bmp', 'BMP'),
                                         ('CMYK', 'jpg', 'JPEG')):
            path = fixtures / f'mode-{mode}.{extension}'
            pattern().convert(mode).save(path, format=format_)
            check_file(path, tolerance=None if mode == 'CMYK' else 0)
            count += 1
        path = fixtures / 'multipage.tiff'
        pattern().save(path, save_all=True, append_images=[Image.new('RGB', (7, 5), 'red')])
        check_file(path)
        count += 1
        for orientation in range(1, 9):
            path = fixtures / f'exif-{orientation}.jpg'
            exif = Image.Exif()
            exif[274] = orientation
            pattern().save(path, quality=100, subsampling=0, exif=exif)
            check_file(path, tolerance=3)
            count += 1
        path = fixtures / 'content-with-arbitrary-extension.dat'
        pattern().save(path, format='PNG')
        check_file(path)
        count += 1

        with test_app() as (base, app):
            source = base / '상대 경로.png'
            pattern().save(source)
            first = result_folder(app, run(app, source, cwd=base, relative=True))
            first_bytes = (first / 'gray.bmp').read_bytes()
            second = result_folder(app, run(app, source))
            assert first != second
            assert (first / 'gray.bmp').read_bytes() == first_bytes
            third = result_folder(app, run(app, first / 'gray.bmp'))
            assert third not in (first, second)
            assert (first / 'gray.bmp').read_bytes() == first_bytes
            check_results(third, Image.open(first / 'gray.bmp').convert('RGB'))
        count += 1

        for name, content in (('empty.jpg', b''), ('text.png', b'not an image'),
                              ('broken.jpg', b'\xff\xd8\xffbroken')):
            source = fixtures / name
            source.write_bytes(content)
            with test_app() as (base, app):
                process = run(app, source)
                assert process.returncode == 1
                assert b'ERROR:' in process.stdout
            count += 1
        with test_app() as (base, app):
            assert run(app, fixtures / 'missing.jpg').returncode == 1
        count += 1
        source = fixtures / 'decoded-too-large.png'
        Image.new('RGB', (5000, 5000), 'white').save(source)
        with test_app() as (base, app):
            assert run(app, source).returncode == 1
            assert not (app / 'results').exists()
        count += 1
        with test_app() as (base, app):
            (app / 'results').write_text('This must not be overwritten.')
            source = fixtures / 'valid.png'
            pattern().save(source)
            assert run(app, source).returncode == 1
            assert (app / 'results').read_text() == 'This must not be overwritten.'
        count += 1

    for photo in sorted((ROOT / 'examples').glob('*.jpg')):
        check_file(photo, tolerance=3)
        count += 1
        print(f'PASS: supplied photo {photo.name}; all three full-resolution effects')
    print(f'PASS: {count} scenarios. Output pixels, Unicode paths, input preservation, '
          'unique result folders, transparency and EXIF orientation verified.')


if __name__ == '__main__':
    main()

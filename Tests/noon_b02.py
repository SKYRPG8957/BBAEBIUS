"""CP06 B02. Offline shader checks, optional local PNG pairs and UE backlight probe."""
import ast
from pathlib import Path
import re
import sys
from statistics import mean, median, quantiles


def require(ok, message):
    if not ok:
        raise AssertionError(message)


def check_shader():
    # Read the actual expression connected to roughness without importing Unreal.
    script = Path(__file__).resolve().parents[1] / 'Scripts/BuildHarena.py'
    module = ast.parse(script.read_text(encoding='utf-8'))
    locks, = [f for f in module.body if isinstance(f, ast.FunctionDef) and f.name == 'locks']
    calls = [n for n in ast.walk(locks) if isinstance(n, ast.Call)
             and isinstance(n.func, ast.Name) and n.func.id == 'custom']
    shaders = {n.args[3].attr: ast.literal_eval(n.args[2]) for n in calls}
    require(len(calls) == 3 and set(shaders) == {'MP_BASE_COLOR', 'MP_ROUGHNESS', 'MP_SPECULAR'},
            'unexpected hair material outputs')
    pins, = [n.value for n in locks.body if isinstance(n, ast.Assign) and n.targets[0].id == 'pins']
    inputs = dict(zip((ast.literal_eval(k) for k in pins.keys), pins.values))
    for name, output in [('Along', 'U'), ('Seed', 'Seed')]:
        require(ast.literal_eval(inputs[name].elts[1]) == output, 'incorrect strand channel')
    require(ast.literal_eval(inputs['Wet'].args[1]) == 'Wetness', 'lost wetness parameter')
    hlsl = re.sub(r'\s+', '', re.sub(r'//.*', '', shaders['MP_ROUGHNESS']))
    match = re.fullmatch(
        r'floatcrown=1\.-smoothstep\((\.\d+),(\.\d+),Along\);'
        r'returnlerp\(\.61,\.48,Wet\)\+\(Seed-\.5\)\*\.103\+(\.\d+)\*crown;', hlsl)
    require(match, 'check the new HLSL against the CPU reference')
    start, end, lift = map(float, match.groups())
    require(.45 <= start < end <= .9 and end - start >= .25, 'abrupt or misplaced fade')
    require(.18 <= lift <= .26, 'unexpected crown roughness increment')

    for seed in range(17):
        for wet in range(17):
            base = .61 - .13 * wet / 16 + (seed / 16 - .5) * .103
            previous = 1.
            for i in range(101):
                t = min(1., max(0., (i / 100 - start) / (end - start)))
                value = base + lift * (1. - t*t*(3. - 2.*t))
                require(.42 < value < .93 and base <= value <= previous, (seed, wet, i))
                if i >= 90:
                    require(value == base, 'tip changed')
                previous = value
    print('PASS B02 roughness, 29189 samples')


def measure(path):
    from PIL import Image  # Only needed when comparing private local captures.
    with Image.open(path) as image:
        require(image.size in ((1600, 900), (1920, 1080)), 'unexpected frame size')
        scale = image.width / 1600

        def luma(rect):
            x0, y0, x1, y1 = (round(n * scale) for n in rect)
            values = []
            for y in range(y0, y1):
                for x in range(x0, x1):
                    r, g, b = image.getpixel((x, y))[:3]
                    values.append(.2126*r + .7152*g + .0722*b)
            return values

        crown = luma((1074, 94, 1140, 120))
        peak = quantiles(crown, n=100, method='inclusive')[-1]
        contrast = peak - median(crown)
        hair = mean(luma((1060, 90, 1192, 166)))
        print(Path(path).name, 'p99 %.2f contrast %.2f hair %.2f' % (peak, contrast, hair))
        return image.size, contrast, hair


def compare(before, after):
    size, old, hair = measure(before)
    other, new, changed = measure(after)
    require(size == other and old > 20, 'check CP06 baseline and frame alignment')
    require(new <= .8 * old, 'crown streak still too strong')
    require(abs(changed - hair) <= .15 * hair, 'hair brightness drift')


def backlight(ue):
    # Opt-in, transient light rotation in the QA game process. No asset writes.
    flags = ue.SystemLibrary.get_command_line().lower().split()
    require(all(x in flags for x in ('-game', '-arenaverify', '-b02backlight')), 'QA only')
    lights = []
    for light in ue.ObjectIterator(ue.DirectionalLightComponent):
        if '/Engine/Maps/Entry.' in light.get_path_name():
            rot = light.get_world_rotation()
            if abs(rot.yaw - 133) < .1 and abs(rot.pitch + 31) < .1:
                lights.append(light)
    sun, = lights
    sun.set_world_rotation(ue.Rotator(roll=0, pitch=-18, yaw=-21), False, False)
    ue.log('B02_BACKLIT ' + str(sun.get_world_rotation()))


if __name__ == '__main__':
    if 'unreal' in sys.modules:
        backlight(sys.modules['unreal'])
    else:
        import argparse
        cli = argparse.ArgumentParser()
        cli.add_argument('--compare', action='append', nargs=2, default=[], metavar=('BEFORE', 'AFTER'))
        check_shader()
        for pair in cli.parse_args().compare:
            compare(*pair)

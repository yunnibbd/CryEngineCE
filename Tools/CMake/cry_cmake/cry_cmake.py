import os
import re
import subprocess
import sys
import tkinter as tk
from tkinter import messagebox, ttk
import winreg


CRYENGINE_DIR = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))


def tool_output(command):
    return subprocess.check_output(
        command, cwd=CRYENGINE_DIR,
        stdin=subprocess.DEVNULL,  # The windowed launcher has no console input to inherit.
        stderr=subprocess.STDOUT, creationflags=subprocess.CREATE_NO_WINDOW, timeout=5,
    ).decode('utf-8', errors='replace')


def cmake_executables():
    directories = [path.strip('"') for path in os.get_exec_path() if path]
    directories.append(os.path.join(os.environ.get('ProgramFiles', ''), 'CMake', 'bin'))
    vswhere = os.path.join(os.environ.get('ProgramFiles(x86)', ''), 'Microsoft Visual Studio',
                           'Installer', 'vswhere.exe')
    if os.path.isfile(vswhere):
        try:
            installs = tool_output([vswhere, '-products', '*', '-prerelease', '-sort',
                                    '-property', 'installationPath', '-utf8'])
            for install in installs.splitlines():
                directories.append(os.path.join(install, 'Common7', 'IDE', 'CommonExtensions',
                                                'Microsoft', 'CMake', 'CMake', 'bin'))
        except (OSError, subprocess.SubprocessError):
            pass
    seen = set()
    for directory in directories:
        exe = os.path.abspath(os.path.join(directory, 'cmake.exe'))
        key = os.path.normcase(exe)
        if key not in seen and os.path.isfile(exe):
            seen.add(key)
            yield exe


def installed_visual_studios():
    installed = {}
    for year, major, express in [(2026, 18, False), (2022, 17, False), (2019, 16, False),
                                 (2017, 15, False), (2015, 14, False), (2015, 14, True)]:
        key = ('WDExpress' if express else 'VisualStudio') + '.DTE.{}.0'.format(major)
        try:
            with winreg.OpenKey(winreg.HKEY_CLASSES_ROOT, key):
                name = 'win64-vs{}'.format(year) + ('-express' if express else '')
                installed[name] = (year, major, express)
        except OSError:
            pass
    return installed


def configure_choices(cmake, installed):
    version = re.search(r'cmake version (\d+)\.(\d+)', tool_output([cmake, '--version']))
    if not version:
        return
    if tuple(map(int, version.groups())) >= (3, 21):
        # CMake resolves inheritance, host conditions, supported generators and user presets.
        for line in tool_output([cmake, '-S', CRYENGINE_DIR, '--list-presets']).splitlines():
            match = re.fullmatch(r'\s*"([^"]+)"(?:\s+-\s+(.*))?\s*', line)
            if match:
                name, title = match.groups()
                if re.fullmatch(r'win64-vs\d+(?:-express)?', name) and name not in installed:
                    continue
                yield name, title or name, []
        return

    # Keep the original Win64 generation path for CMake versions predating schema 3.
    generators = tool_output([cmake, '--help'])
    for name, (year, major, express) in installed.items():
        generator = 'Visual Studio {} {}'.format(major, year)
        if generator not in generators:
            continue
        title = 'Visual Studio {}{} Win64'.format(year, ' Express' if express else '')
        directory = 'solutions/win64' if express else 'solutions_cmake/win64'
        yield name, title, ['-G', generator, '-A', 'x64', '-B', os.path.join(CRYENGINE_DIR, directory),
                            '-DCMAKE_TOOLCHAIN_FILE=' + os.path.join(CRYENGINE_DIR, 'Tools', 'CMake',
                                                                    'toolchain', 'windows', 'WindowsPC-MSVC.cmake')]


def configurations():
    installed = installed_visual_studios()
    choices = {}
    errors = []
    for cmake in cmake_executables():
        gui = os.path.join(os.path.dirname(cmake), 'cmake-gui.exe')
        if not os.path.isfile(gui):
            gui = None
        try:
            for name, title, legacy_args in configure_choices(cmake, installed):
                # Prefer a preset-capable installation and then one that ships the GUI.
                rank = (not legacy_args, bool(gui))
                if name not in choices or rank > choices[name]['rank']:
                    choices[name] = dict(name=name, title=title, cmake=cmake, gui=gui,
                                         legacy_args=legacy_args, rank=rank)
        except subprocess.CalledProcessError as error:
            errors.append(error.output.decode('utf-8', errors='replace').strip())
        except (OSError, subprocess.SubprocessError) as error:
            errors.append(str(error))
    if not choices:
        raise RuntimeError('\n'.join(errors) or 'Install CMake 3.21 or newer to load the platform presets.')
    return list(choices.values())


def configure(config):
    name, cmake, gui = config['name'], config['cmake'], config['gui']
    args = config['legacy_args'] or ['--preset', name]
    command = [cmake, '-Wno-dev', '-S', CRYENGINE_DIR] + args
    if gui:
        subprocess.call(command, cwd=CRYENGINE_DIR, creationflags=subprocess.CREATE_NEW_CONSOLE)
        gui_args = ['-B', args[args.index('-B') + 1]] if config['legacy_args'] else ['--preset=' + name]
        subprocess.Popen([gui, '-S', CRYENGINE_DIR] + gui_args, cwd=CRYENGINE_DIR)
        return

    # The VS copy of CMake has no GUI. Use the output directory resolved by CMake itself.
    result = subprocess.run(command, cwd=CRYENGINE_DIR, stdin=subprocess.DEVNULL,
                            stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            creationflags=subprocess.CREATE_NO_WINDOW)
    output = result.stdout.decode('utf-8', errors='replace')
    if result.returncode:
        raise RuntimeError(output[-3500:])
    match = re.search(r'^-- Build files have been written to: (.+)$', output, re.MULTILINE)
    build = match.group(1).strip() if match else None
    if build and name.startswith('win64-vs'):
        subprocess.Popen([cmake, '--open', build], creationflags=subprocess.CREATE_NO_WINDOW)
    else:
        messagebox.showinfo('CRYENGINE CMake Project Generator',
                            'Build files generated in:\n{}'.format(build or CRYENGINE_DIR))


def center_window(win):
    win.update_idletasks()
    width = win.winfo_width()
    height = win.winfo_height()
    x = (win.winfo_screenwidth() // 2) - (width // 2)
    y = (win.winfo_screenheight() // 2) - (height // 2)
    win.geometry('{}x{}+{}+{}'.format(width, height, x, y))


class Application(tk.Frame):

    config_path = os.path.expandvars(r'%APPDATA%\Crytek\CryENGINE')

    def __init__(self, master=None):
        super().__init__(master)
        self.parent = master
        self.parent.title('CRYENGINE CMake Project Generator')
        self.parent.minsize(300, 100)
        self.configs = configurations()

        tk.Label(self, text='Platform preset').pack()
        self.configs_box = ttk.Combobox(self, state='readonly', width=40,
                                        values=[c['title'] for c in self.configs])
        index = 0
        try:
            with open(os.path.join(self.config_path, 'cry_cmake.cfg')) as saved:
                previous = saved.read().strip()
            index = next((i for i, c in enumerate(self.configs)
                          if previous in (c['name'], c['title'])), 0)
        except OSError:
            pass
        self.configs_box.current(index)
        self.configs_box.pack()
        self.generate = tk.Button(self, text='Generate', command=self.generate_cmd)
        self.generate.pack()
        self.pack()

    def generate_cmd(self):
        config = self.configs[self.configs_box.current()]
        try:
            self.generate.configure(state='disabled', text='Configuring...')
            self.update_idletasks()
            configure(config)
            os.makedirs(self.config_path, exist_ok=True)
            with open(os.path.join(self.config_path, 'cry_cmake.cfg'), 'w') as saved:
                saved.write(config['name'])
            self.parent.destroy()
        except Exception as error:
            self.generate.configure(state='normal', text='Generate')
            messagebox.showerror('CMake configuration failed', str(error), parent=self.parent)


def main():
    try:
        iconfile = "icon.ico"
        if not hasattr(sys, "frozen"):
            iconfile = os.path.join(os.path.dirname(__file__), iconfile)
        else:
            iconfile = os.path.join(sys.prefix, iconfile)

        root = tk.Tk()
        root.iconbitmap(iconfile)
        app = Application(master=root)
        center_window(root)
        app.mainloop()
    except Exception as e:
        messagebox.showerror('CRYENGINE CMake Project Generator', str(e))

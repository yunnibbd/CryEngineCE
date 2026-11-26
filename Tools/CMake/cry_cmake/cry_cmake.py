
import os
import sys
import subprocess
import tkinter as tk
from tkinter import ttk
from tkinter import messagebox


CURRENT_DIR = os.path.dirname(os.path.abspath(__file__))

# CRYENGINE_DIR = os.path.abspath(os.path.join(CURRENT_DIR,'../../../'))
CRYENGINE_DIR = os.getcwd()
CMAKE_DIR = os.path.abspath(os.path.join(CRYENGINE_DIR, 'Tools', 'CMake'))
CMAKE_EXE = os.path.abspath(os.path.join(CMAKE_DIR, 'Win32', 'bin', 'cmake.exe'))
CMAKE_GUI_EXE = os.path.abspath(os.path.join(CMAKE_DIR, 'Win32', 'bin', 'cmake-gui.exe'))
CODE_SDKS_DIR = os.path.abspath(os.path.join(CRYENGINE_DIR, 'Code', 'SDKs'))

VS2026_GENERATOR = 'Visual Studio 18 2026'

CONFIGS = [
    # Visual Studio 2015 Express
    {
        'title': 'Visual Studio 2015 Express Win64',
        'cmake_toolchain': 'toolchain/windows/WindowsPC-MSVC.cmake',
        'cmake_generator': 'Visual Studio 14 2015 Win64',
        'cmake_builddir': 'solutions/win64',
        'compiler': {
            'key_path': r'\WDExpress.DTE.14.0'
        }
    },
    # Visual Studio 2015
    {
        'title': 'Visual Studio 2015 Win64',
        'cmake_toolchain': r'toolchain\windows\WindowsPC-MSVC.cmake',
        'cmake_generator': 'Visual Studio 14 2015 Win64',
        'cmake_builddir': 'solutions_cmake/win64',
        'compiler': {
            'key_path': r'\VisualStudio.DTE.14.0'
        }
    },
    # Visual Studio 2017
    {
        'title': 'Visual Studio 2017 Win64',
        'cmake_toolchain': r'toolchain\windows\WindowsPC-MSVC.cmake',
        'cmake_generator': 'Visual Studio 15 2017 Win64',
        'cmake_builddir': 'solutions_cmake/win64',
        'compiler': {
            'key_path': r'\VisualStudio.DTE.15.0'
        }
    },
    # Visual Studio 2019
    {
        'title': 'Visual Studio 2019 Win64',
        'cmake_toolchain': r'toolchain\windows\WindowsPC-MSVC.cmake',
        'cmake_generator': 'Visual Studio 16 2019',
        'cmake_options': ['-A', 'x64'],
        'cmake_builddir': 'solutions_cmake/win64',
        'compiler': {
            'key_path': r'\VisualStudio.DTE.16.0'
        }
    },
    # Visual Studio 2022
    {
        'title': 'Visual Studio 2022 Win64',
        'cmake_toolchain': r'toolchain\windows\WindowsPC-MSVC.cmake',
        'cmake_generator': 'Visual Studio 17 2022',
        'cmake_options': ['-A', 'x64'],
        'cmake_builddir': 'solutions_cmake/win64',
        'compiler': {
            'key_path': r'\VisualStudio.DTE.17.0'
        }
    },
    # Visual Studio 2026
    {
        'title': 'Visual Studio 2026 Win64',
        'cmake_toolchain': r'toolchain\windows\WindowsPC-MSVC.cmake',
        'cmake_generator': VS2026_GENERATOR,
        'cmake_options': ['-A', 'x64'],
        'cmake_builddir': 'solutions_cmake/win64_vs2026',
        'compiler': {
            'key_path': r'\VisualStudio.DTE.18.0'
        }
    }
]


def valid_configs():
    try:
        import winreg

        def valid_config(c):
            try:
                registry = winreg.ConnectRegistry(None, winreg.HKEY_CLASSES_ROOT)
                key = winreg.OpenKey(registry, c['compiler']['key_path'])
                return True
            except:
                return False
        return [c for c in CONFIGS if valid_config(c)]

    except ImportError:
        return CONFIGS

CONFIGS = valid_configs()


def center_window(win):
    win.update_idletasks()
    width = win.winfo_width()
    height = win.winfo_height()
    x = (win.winfo_screenwidth() // 2) - (width // 2)
    y = (win.winfo_screenheight() // 2) - (height // 2)
    win.geometry('{}x{}+{}+{}'.format(width, height, x, y))


def tool_output(command):
    return subprocess.check_output(
        command,
        stderr=subprocess.DEVNULL,
        creationflags=subprocess.CREATE_NO_WINDOW,
        timeout=5,
    ).decode('utf-8', errors='replace')


def visual_studio_2026_cmake_paths():
    installer = os.path.join(os.environ.get('ProgramFiles(x86)', ''),
                             'Microsoft Visual Studio', 'Installer')
    vswhere = os.path.join(installer, 'vswhere.exe')
    if not os.path.isfile(vswhere):
        return []

    try:
        installations = tool_output([
            vswhere, '-products', '*', '-version', '[18.0,19.0)', '-prerelease',
            '-property', 'installationPath', '-utf8',
        ]).splitlines()
    except (OSError, subprocess.SubprocessError):
        return []

    cmake_path = os.path.join('Common7', 'IDE', 'CommonExtensions', 'Microsoft',
                              'CMake', 'CMake', 'bin', 'cmake.exe')
    return [os.path.join(installation, cmake_path)
            for installation in installations if installation]


def cmake_tools(generator):
    if generator != VS2026_GENERATOR:
        return CMAKE_EXE, CMAKE_GUI_EXE

    candidates = [CMAKE_EXE]
    candidates.extend(os.path.join(directory.strip('"'), 'cmake.exe')
                      for directory in os.get_exec_path() if directory)
    candidates.extend(visual_studio_2026_cmake_paths())

    command_line_cmake = None
    for cmake in candidates:
        if not os.path.isfile(cmake):
            continue
        try:
            generators = tool_output([cmake, '--help'])
        except (OSError, subprocess.SubprocessError):
            continue
        if not any(line.lstrip(' *').partition('=')[0].strip() == generator
                   for line in generators.splitlines()):
            continue

        gui = os.path.join(os.path.dirname(cmake), 'cmake-gui.exe')
        if os.path.isfile(gui):
            return cmake, gui
        if command_line_cmake is None:
            command_line_cmake = cmake

    if command_line_cmake is not None:
        return command_line_cmake, None
    raise RuntimeError(
        'Visual Studio 2026 requires CMake 4.2 or later. '
        'Install CMake or add the C++ CMake tools for Windows component '
        'in Visual Studio Installer.'
    )


def cmake_configure(generator, srcdir, builddir, cmakeexe=CMAKE_EXE,
                    options=(), toolchain=None, cmake_gui_exe=CMAKE_GUI_EXE):
    srcdir = srcdir.replace('\\', '/')
    builddir = builddir.replace('\\', '/')
    cmake_command = [
        cmakeexe, '-Wno-dev', '-S', srcdir, '-B', builddir, '-G', generator,
    ]
    if toolchain:
        cmake_command.append('-DCMAKE_TOOLCHAIN_FILE=' + toolchain.replace('\\', '/'))
    cmake_command.extend(options)

    result = subprocess.call(cmake_command, creationflags=subprocess.CREATE_NEW_CONSOLE)
    if cmake_gui_exe is not None:
        subprocess.Popen([cmake_gui_exe, '-S', srcdir, '-B', builddir])
    elif result == 0:
        subprocess.Popen([cmakeexe, '--open', builddir],
                         creationflags=subprocess.CREATE_NO_WINDOW)
    else:
        raise subprocess.CalledProcessError(result, cmake_command)
    sys.exit(0)


class Application(tk.Frame):

    config_path = os.path.expandvars(r'%APPDATA%\Crytek\CryENGINE')
    
    def __init__(self, master=None):
        super().__init__(master)
        self.parent = master
        self.parent.title("CRYENGINE CMake Project Generator")
        self.parent.minsize(300, 100)
        
        if not os.path.exists(self.config_path):
            os.makedirs(self.config_path)
        
        self.pack()
        self.create_widgets()

    def create_widgets(self):
        tk.Label(self, text="Generate Configuration: ").pack()

        self.newselection = ''
        self.box_value = tk.StringVar()
        self.configs_box = ttk.Combobox(self, textvariable=self.box_value, width=40)
        # self.configs_box.minsize(300, 100);

        config_list = []
        for config in CONFIGS:
            config_list.append(config['title'])
        self.configs_box['values'] = config_list

        i = 0
        try:
            with open(os.path.join(self.config_path, r'cry_cmake.cfg'), 'r') as f:
                last_choice = f.read()
            for c in CONFIGS:
                if c['title'] == last_choice:
                    i = CONFIGS.index(c)
        except:
            pass
        self.configs_box.current(i)
        # self.configs_box.bind("<<ComboboxSelected>>", self.newselection)
        # self.configs_box.grid(column=0, row=0)
        # self.configs_box.pack(side="top")
        self.configs_box.pack()

        self.generate = tk.Button(self)
        self.generate["text"] = "Generate Solution"
        self.generate["command"] = self.generate_cmd
        # self.generate.pack(side="top")
        self.generate.pack()

        # self.quit = tk.Button(self, text="QUIT", fg="red",command=root.destroy)
        # self.quit.pack(side="bottom")

    def generate_cmd(self):
        try:
            current = self.configs_box.current()
            config = CONFIGS[current]
            cmakeexe, cmake_gui_exe = cmake_tools(config['cmake_generator'])
            with open(os.path.join(self.config_path, r'cry_cmake.cfg'), 'w') as f:
                f.write(config['title'])
            self.parent.destroy()
            cmake_configure(
                generator=config['cmake_generator'],
                srcdir=CRYENGINE_DIR,
                builddir=os.path.join(CRYENGINE_DIR, config['cmake_builddir']),
                toolchain=os.path.join(CMAKE_DIR, config['cmake_toolchain']),
                options=config.get('cmake_options', ()),
                cmakeexe=cmakeexe,
                cmake_gui_exe=cmake_gui_exe,
            )
        except Exception as e:
            tk.messagebox.showerror("Error", "An error occured:\r\n{}".format(e))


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
        tk.messagebox.showerror("Error", "An error occured:\r\n{}".format(e))

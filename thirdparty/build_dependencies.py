import glob
import os
import re
import subprocess
import shutil
import sys

from zipfile import ZipFile

script_dir = os.path.dirname(os.path.abspath(__file__))
temp_dir = os.path.join(script_dir, "temp")
bins_dir = os.path.join(script_dir, "bins")
include_dir = os.path.join(script_dir, "include")
libs_dir = os.path.join(script_dir, "libs")

def delete_temp_folder():
    if os.path.exists(temp_dir):
        shutil.rmtree(temp_dir)

def delete_libs_folders():
    if os.path.exists(bins_dir):
        shutil.rmtree(bins_dir)
    
    if os.path.exists(include_dir):
        shutil.rmtree(include_dir)

    if os.path.exists(libs_dir):
        shutil.rmtree(libs_dir)

def copy_libs(source: str):
    for path in glob.glob(source + '/**', recursive=True):
        if os.path.isfile(path):
            if re.search(r'\.(lib|dylib|a)$', path):
                shutil.copy(path, libs_dir, follow_symlinks=False)
            elif re.search(r'\.(pdb|dll|so|so(\.\d{0,}){0,})$', path):
                shutil.copy(path, bins_dir, follow_symlinks=False)

def glew_build():
    print("\n============================================================================")
    print("Start Building GLEW")
    print("============================================================================\n")

    glew_dir = os.path.join(temp_dir, "glew-2.2.0")
    glew_build_dir = os.path.join(glew_dir, "new_build")
    
    with ZipFile(os.path.join(script_dir, "glew-2.2.0.zip"), "r") as glew_zip:
        glew_zip.extractall(temp_dir)
        
        glew_cmake_config_args = ['-B' + glew_build_dir,
                                  '-DBUILD_UTILS=OFF',
                                  '-DBUILD_SHARED_LIBS=ON',
                                  # GLEW 2.2.0 asks for CMake 2.8, which CMake 4 refuses.
                                  '-DCMAKE_POLICY_VERSION_MINIMUM=3.5']
        glew_cmake_build_args = []
        if os.name == 'nt':
            glew_cmake_build_args.append('--config Release')
        subprocess.run(['cmake', os.path.join(glew_dir, "build/cmake")] + glew_cmake_config_args, check=True)
        subprocess.run(['cmake', '--build', glew_build_dir], check=True)

        print("Copying include files")

        shutil.copytree(os.path.join(glew_dir, "include"), include_dir, dirs_exist_ok=True)

        print("Copying libraries")
        copy_libs(glew_build_dir)

    print("\n============================================================================")
    print("Finish Building GLEW")
    print("============================================================================\n")

def glm_unpack():
    print("\n============================================================================")
    print("Unpacking GLM")
    print("============================================================================\n")

    with ZipFile(os.path.join(script_dir, "glm-0.9.9.8.zip"), "r") as glm_zip:
        glm_zip.extractall(temp_dir)
        shutil.copytree(os.path.join(temp_dir, "glm/glm"), os.path.join(include_dir, "glm"),  dirs_exist_ok=True)


def stb_unpack():
    print("\n============================================================================")
    print("Unpacking STB")
    print("============================================================================\n")

    with ZipFile(os.path.join(script_dir, "stb.zip"), "r") as stb_zip:
        stb_zip.extractall(temp_dir)
        shutil.copy(os.path.join(temp_dir, "stb/stb_image.h"), os.path.join(include_dir, "stb"))

def main():
    try:
        print("\n============================================================================")
        print("Creating directories")
        print("============================================================================\n")

        delete_temp_folder()
        delete_libs_folders()

        os.mkdir(temp_dir)
        os.mkdir(bins_dir)
        os.mkdir(include_dir)
        os.mkdir(os.path.join(include_dir, "stb"))
        os.mkdir(libs_dir)

        glew_build()
        glm_unpack()
        stb_unpack()

    except Exception as e:
        print(f"An error occurred: {e}")
        delete_libs_folders()
        sys.exit(1)

    finally:
        delete_temp_folder()

if __name__ == '__main__':
    main()
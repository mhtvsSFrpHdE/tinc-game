import os
import subprocess
import sys

# How to use:
#   -Prepare   generate .pot from source (GenerateTranslatePot.bat), then merge it
#              into existing .po by msgmerge
#   -Publish   after .po was translated and saved by poedit, drop obsolete entry
#              by msgattrib, then merge every .po group into its own .po and
#              compile one .mo per group (tinc-game.mo, updater.mo)

poDirectory = 'po'
prepareStageScript = 'GenerateTranslatePot.bat'


def find_files(directory, extension):
    found = []
    for root, dirs, files in os.walk(directory):
        for file in files:
            if file.endswith(extension):
                full_path = os.path.join(root, file)
                found.append(full_path)
    return found


def run_stage_script(script_name):
    script_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), script_name)
    result = subprocess.run([script_path])
    if result.returncode != 0:
        print(f"{script_name} failed with exit code {result.returncode}")
        return False
    return True


def run_update_translation(file_path):
    pot_path = os.path.splitext(file_path)[0] + '.pot'
    updateTranslationCommand = ['msgmerge', '--update', '--backup=none', file_path, pot_path]
    subprocess.run(updateTranslationCommand)


def run_delete_obsolete(file_path):
    deleteObsoleteCommand = ['msgattrib', '--no-obsolete', '--force-po', '-o', file_path, file_path]
    subprocess.run(deleteObsoleteCommand)


def prepare():
    if run_stage_script(prepareStageScript) == False:
        return 1
    for file in find_files(poDirectory, '.po'):
        run_update_translation(file)
    return 0


def publish():
    for file in find_files(poDirectory, '.po'):
        run_delete_obsolete(file)
    import MergeTranslatePo
    MergeTranslatePo.main()
    return 0


def print_usage():
    print("Usage: TranslationsManager.py -Prepare")
    print("       TranslationsManager.py -Publish")


if __name__ == '__main__':
    if len(sys.argv) < 2:
        print_usage()
        sys.exit(1)

    option = sys.argv[1]
    if option == '-Prepare':
        sys.exit(prepare())
    if option == '-Publish':
        sys.exit(publish())

    print_usage()
    sys.exit(1)

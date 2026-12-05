import subprocess
import os
from pathlib import Path

# Exist solution to merge po files doesn't reserve translated text for unknown reason
# Have tried:
# PoEdit, update from po
# msgcat or msgmerge
# This python script use first po file as header and put all translated msg together
# to improve translate load speed
#
# po files are grouped by the prefix before the first '-', and every group is
# merged into its own catalog. That matters because the game and the updater
# are separate programs loading separate catalogs at runtime:
#   tinc-game/src/App.cpp  -> wxLocale::AddCatalog("tinc-game") -> tinc-game.mo
#   updater/App.cpp        -> wxLocale::AddCatalog("updater")   -> updater.mo
# Some msgid are shared by both groups (Retry, Cancel, Unknown error) and they
# are translated separately, so flattening everything into one catalog would
# silently drop one of the two translations.
#
# File name format: <catalog>-<anything>.po
#   tinc-game-MainFrame.po      -> tinc-game.mo
#   updater-MainFrame_SRV.po    -> updater.mo
#
# Catalog names must be listed explicitly: splitting on the first '-' would turn
# "tinc-game-MainFrame.po" into catalog "tinc", because the catalog name itself
# contains a dash.
languageCode = 'zh'
poDirectory = Path('po') / languageCode

# Longest prefix wins, so a future "tinc-game-updater" would not land in "tinc-game"
catalogNames = ['tinc-game', 'updater']


def catalog_name(poPath):
    for name in catalogNames:
        if poPath.stem == name or poPath.stem.startswith(name + '-'):
            return name
    raise ValueError(f"po file {poPath.name} does not match any catalog in catalogNames {catalogNames}")


def collect_po_groups(directory):
    groups = {}
    for poFile in sorted(directory.glob('*.po')):
        if poFile.is_file() == False:
            continue
        # Skip the merged output of the previous run ("tinc-game.po"), it is
        # the result, not a source. Re-reading it would duplicate every entry.
        if poFile.stem in catalogNames:
            continue
        groups.setdefault(catalog_name(poFile), []).append(poFile)
    return groups


def collect_file_header(poFile):
    # Header ends right after the X-Generator line, same marker this script
    # has always used to split header from entries
    headerLines = []
    with open(poFile, 'r', encoding='utf-8') as f:
        for line in f:
            headerLines.append(line)
            if line.startswith('"X-Generator:'):
                break
    return headerLines


def collect_file_body(poFile):
    bodyLines = []
    headerSkipped = False
    with open(poFile, 'r', encoding='utf-8') as f:
        for line in f:
            if line.startswith('"X-Generator:'):
                headerSkipped = True
                continue
            if headerSkipped:
                bodyLines.append(line)
    return bodyLines


def merge_group(name, poFiles):
    if len(poFiles) == 0:
        return

    # The first po file in the group provides the header, every file provides entries
    firstFileHeaderLines = collect_file_header(poFiles[0])
    allLines = []
    for poFile in poFiles:
        allLines.extend(collect_file_body(poFile))

    tempOutputFilePath = poDirectory / f'{name}.temp.po'
    uniqueResultFilePath = poDirectory / f'{name}.po'
    compiledResultFilePath = poDirectory / f'{name}.mo'

    # Save combined file
    # msguniq and msgfmt both overwrite their output, so nothing is deleted first
    with open(tempOutputFilePath, 'w', encoding='utf-8') as file:
        file.writelines(firstFileHeaderLines)
        file.writelines(allLines)

    # Remove duplicate
    uniqueResult = subprocess.run(["msguniq", tempOutputFilePath, "-o", uniqueResultFilePath], capture_output=True, text=True)
    print(uniqueResult.stdout)
    if tempOutputFilePath.exists():
        tempOutputFilePath.unlink()
    if uniqueResult.returncode != 0:
        print(f"msguniq failed for {name} with exit code {uniqueResult.returncode}")
        return

    # Compile
    compileResult = subprocess.run(["msgfmt", "-o", compiledResultFilePath, uniqueResultFilePath], capture_output=True, text=True)
    print(compileResult.stdout)
    if compileResult.returncode != 0:
        print(f"msgfmt failed for {name} with exit code {compileResult.returncode}")
        return
    print(f"Compiled: {compiledResultFilePath}")


def main():
    groups = collect_po_groups(poDirectory)
    staleCatalogs = [moFile.stem for moFile in poDirectory.glob('*.mo') if moFile.stem not in groups]
    for staleName in staleCatalogs:
        print(f"Warning: {staleName}.mo has no matching po group, left untouched")

    for name, poFiles in groups.items():
        print(f"=== {name}.mo <- {len(poFiles)} po file(s) ===")
        merge_group(name, poFiles)


if __name__ == '__main__':
    main()

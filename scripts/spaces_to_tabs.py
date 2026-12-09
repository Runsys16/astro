#!/usr/bin/env python3
import sys
import re
from pathlib import Path

def convert_file(filepath: Path, spaces_per_tab: int = 4) -> bool:
	try:
		# Lecture brute pour détecter précisément la présence de \r\n (CRLF)
		raw_bytes = filepath.read_bytes()
		content = raw_bytes.decode("utf-8")
	except UnicodeDecodeError:
		print(f"[IGNORÉ] Fichier non UTF-8 : {filepath}")
		return False

	has_crlf = "\r" in content
	# Normalise CRLF (\r\n) et CR (\r) en LF (\n)
	normalized = content.replace("\r\n", "\n").replace("\r", "\n")

	lines = normalized.splitlines(keepends=True)
	new_lines = []
	indent_changed = False

	# Capture uniquement les espaces/tabulations en tout début de ligne
	leading_ws_re = re.compile(r'^([ \t]+)')

	for line in lines:
		match = leading_ws_re.match(line)
		if match:
			indent = match.group(1)
			expanded = indent.replace('\t', ' ' * spaces_per_tab)
			num_tabs = len(expanded) // spaces_per_tab
			rem_spaces = len(expanded) % spaces_per_tab
			new_indent = ('\t' * num_tabs) + (' ' * rem_spaces)

			if new_indent != indent:
				line = new_indent + line[len(indent):]
				indent_changed = True

		new_lines.append(line)

	if indent_changed or has_crlf:
		# newline="\n" garantit des fins de ligne strictement LF (Unix/Linux)
		with filepath.open("w", encoding="utf-8", newline="\n") as f:
			f.write("".join(new_lines))

		details = []
		if indent_changed:
			details.append("4 espaces -> TAB")
		if has_crlf:
			details.append("CRLF -> LF")
		print(f"[MODIFIÉ] {filepath} ({', '.join(details)})")
		return True
	else:
		print(f"[OK]      {filepath} (aucun changement)")
		return False

def resolve_targets(patterns: list[str]) -> list[Path]:
	matched_files = []
	seen = set()

	for pat in patterns:
		p = Path(pat)
		# 1. Chemin de fichier direct existant
		if p.is_file():
			resolved = p.resolve()
			if resolved not in seen:
				seen.add(resolved)
				matched_files.append(p)
			continue

		# 2. Expression régulière sur les fichiers de l'arborescence
		try:
			rx = re.compile(pat)
		except re.error as e:
			print(f"[ERREUR] Regex invalide '{pat}' : {e}")
			continue

		found_any = False
		for file in sorted(Path(".").rglob("*")):
			if file.is_file() and ".git" not in file.parts:
				if rx.search(file.name) or rx.search(str(file)):
					resolved = file.resolve()
					if resolved not in seen:
						seen.add(resolved)
						matched_files.append(file)
					found_any = True

		if not found_any:
			print(f"[AVERTISSEMENT] Aucun fichier ne correspond à : {pat}")

	return matched_files

def main():
	#nb = len(sys.argv)
	#print( f"Nb args {nb}" )
	if len(sys.argv) < 2:
		print("Usage : python3 spaces_to_tabs.py <fichier_ou_regex> [...]")
		print("Exemples :")
		print("  python3 spaces_to_tabs.py src/connexion_mgr.cpp")
		print('  python3 spaces_to_tabs.py ".*\\.(cpp|h|ino)$"')
		sys.exit(1)

	files = resolve_targets(sys.argv[1:])
	for f in files:
		convert_file(f)

if __name__ == "__main__":
	main()


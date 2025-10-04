#!/usr/bin/env python3
# pfn_to_node.py
import os,sys
from pathlib import Path

# Read block size (bytes) — hex in sysfs
block_size_path = Path("/sys/devices/system/memory/block_size_bytes")
if not block_size_path.exists():
    print("ERROR: /sys/devices/system/memory/block_size_bytes missing. Try enabling CONFIG_MEMORY_HOTPLUG or use another method.", file=sys.stderr)
    sys.exit(2)

block_size = int(block_size_path.read_text().strip(), 16)
page_size = os.sysconf("SC_PAGE_SIZE")
sections_per_block = block_size // page_size

# Build section -> node map by scanning /sys/devices/system/node/node*/memory*
section_to_node = {}
node_dir = Path("/sys/devices/system/node")
for node in node_dir.glob("node*"):
    n = node.name
    if not n.startswith("node"):
        continue
    nid = int(n[4:])
    for memlink in node.glob("memory*"):
        try:
            # memlink looks like ".../nodeX/memoryY" -> realpath .../memory/memoryY
            target = os.readlink(str(memlink))
        except OSError:
            continue
        # extract memoryY
        base = Path(memlink.name)  # memoryY
        if base.name.startswith("memory"):
            sec = int(base.name[len("memory"):])
            section_to_node[sec] = nid

# helper: convert pfn -> node (if known)
def pfn_to_node(pfn):
    section = pfn // sections_per_block
    return section_to_node.get(section, None)

if __name__ == "__main__":
    if len(sys.argv) < 2:
        print("Usage: pfn_to_node.py <pfn> [<pfn> ...]")
        sys.exit(1)
    for a in sys.argv[1:]:
        pfn = int(a, 0)
        nid = pfn_to_node(pfn)
        print(f"pfn={pfn} section={pfn//sections_per_block} node={nid}")


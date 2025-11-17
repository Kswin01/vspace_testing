import argparse
from sdfgen import SystemDescription, Sddf, DeviceTree

ProtectionDomain = SystemDescription.ProtectionDomain
Channel = SystemDescription.Channel
MemoryRegion = SystemDescription.MemoryRegion
Map = SystemDescription.Map

PLATFORM = "qemu_virt_aarch64"

def generate_sdf(sdf_file: str, output_dir: str):
    parent = ProtectionDomain("parent", "parent.elf", priority=55, child_pts=True)
    child = ProtectionDomain("child", "child.elf", priority=50)

    child_pds = [
        child,
    ]

    pds = [
        parent,
    ]

    for child in child_pds:
        parent.add_child_pd(child)

    for pd in pds:
        sdf.add_pd(pd)

    ch = Channel(child, parent, a_id = 1, b_id = 1, pp_a = True)
    sdf.add_channel(ch)

    # mr = MemoryRegion("mr1", 0x1000)
    # sdf.add_mr(mr)
    # map = Map(mr, 0x600000, "rw")
    # parent.add_map(map)

    small_mapping_region = MemoryRegion(sdf, "small_region", 0x1000)
    sdf.add_mr(small_mapping_region)
    small_map = Map(small_mapping_region, 0x900000, "rw", setvar_vaddr="small_mapping_mr")
    parent.add_map(small_map)

    large_mapping_region = MemoryRegion(sdf, "large_region", 0x200000, page_size=MemoryRegion.PageSize.LargePage)
    sdf.add_mr(large_mapping_region)
    large_map = Map(large_mapping_region, 0xa00000, "rw", setvar_vaddr="large_mapping_mr")
    parent.add_map(large_map)


    with open(f"{output_dir}/{sdf_file}", "w+") as f:
        f.write(sdf.render())

if __name__ == '__main__':
    parser = argparse.ArgumentParser()
    sdf = SystemDescription(arch=SystemDescription.Arch.AARCH64, paddr_top=0xa_000_000)
    parser.add_argument("--output", required=True)
    parser.add_argument("--sdf", required=True)

    args = parser.parse_args()

    generate_sdf(args.sdf, args.output)
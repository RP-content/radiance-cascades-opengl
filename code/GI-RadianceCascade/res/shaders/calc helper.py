import math
from math import ceil

viewportW = 1920
viewportH = 1080

c0_spacing = 2
c0_rays = 4

spacing_factor = 2
ray_factor = 2


def getRaysInCascade(c: int):
    return c0_rays * (ray_factor ** c)

def getCascadeIntervallLength(c:int):
    return 2**0.5 * 2**c

def getProbesInCascade(c: int):
    return ceil(viewportW * viewportH / (c0_spacing ** 2) / (spacing_factor**(2*c)))

def getStorageInCascadeLayout(c: int):
    return viewportW * viewportH / 2**c

def getNeededStorageInCascade(c:int):
    return getRaysInCascade(c)*getProbesInCascade(c)


if __name__ == '__main__':
    print("\n")
    stn = 0
    for i in range(11):
        stn += getNeededStorageInCascade(i)
        pr2 =2**ceil(math.log(getProbesInCascade(i),2))
        print(f"Probes(2): {pr2}, Storage: {math.sqrt(pr2*getRaysInCascade(i))}")
        print(f"Cascade: {i},"
              f"t: {2**i},"
              f" Rays: {getRaysInCascade(i)},"
              f" Probes: {getProbesInCascade(i)},"
              f" StorageL: {getStorageInCascadeLayout(i)},"
              f" StorageN: {getNeededStorageInCascade(i)}")

    print(f"Total Storage needed: {stn}")
    print(f"Storage in 2C0: {1920*1080*2}")
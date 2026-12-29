# LineageOS 16.0 for the Samsung Galaxy Ace 4 LTE (SM-G357FZ, heatqlte)

Port of the tibixh cm-14.1 heatqlte sources to the same Galaxy-MSM8916 lineage-16.0 base that rossa uses. Original device work by Tibixh.

**Status:** the kernel compiles and the product configuration evaluates. The full ROM zip has not been built and nothing has been booted on a phone.

## Build

You need 64-bit Linux, 16 GB RAM (or RAM plus swap), and about 200 GB free on a case-sensitive disk (150 GB is tight). On Windows, use a VM with that much memory or WSL2 with the tree inside the Linux disk, not under `/mnt/c`. Ubuntu 20.04 is a good match because it still has Python 2.

```bash
sudo apt install bc bison build-essential ccache curl flex g++-multilib gcc-multilib git gnupg gperf \
  imagemagick lib32ncurses5-dev lib32readline-dev lib32z1-dev liblz4-tool libncurses5 libncurses5-dev \
  libsdl1.2-dev libssl-dev libxml2 libxml2-utils lzop pngcrush python2 python3 rsync schedtool \
  squashfs-tools xsltproc zip zlib1g-dev
sudo ln -sf /usr/bin/python2 /usr/bin/python
mkdir -p ~/bin && curl https://storage.googleapis.com/git-repo-downloads/repo > ~/bin/repo && chmod a+x ~/bin/repo
export PATH=~/bin:$PATH
git config --global user.name "you"; git config --global user.email "you@example.com"

mkdir -p ~/lineage16 && cd ~/lineage16
repo init -u https://github.com/LineageOS/android.git -b lineage-16.0 --depth=1
curl --create-dirs -fL -o .repo/local_manifests/heatqlte.xml https://raw.githubusercontent.com/notnoelchannel2/android_device_samsung_heatqlte/lineage-16.0/heatqlte.xml
repo sync -c --no-clone-bundle --no-tags -j4

export LC_ALL=C
source build/envsetup.sh
lunch lineage_heatqlte-userdebug
make -j4 bacon
python3 device/samsung/heatqlte/tests/verify.py --images out/target/product/heatqlte
```

Use only this local manifest. rossa and heatqlte use different kernel branches at the same path, so sync them in separate trees.

## Repositories

All on the `lineage-16.0` branch of notnoelchannel2. Every other device repository in `heatqlte.xml` is pinned to an exact commit.

| Repository | Based on |
| --- | --- |
| android_device_samsung_heatqlte | tibixh cm-14.1 and rossa lineage-16.0 |
| android_kernel_samsung_heatqlte | android_kernel_samsung_rossa lineage-16.0 |
| android_vendor_samsung_heatqlte | tibixh cm-14.1 |
| android_device_samsung_msm8916-common | shared with rossa |

## Differences from 14.1

* Sensors: the Android 4.4 HAL has no batch() or flush(), so the common wrapper would crash. `sensors/` holds a wrapper that supplies them. It is selected with `ro.hardware.sensors`.
* RIL: SamsungQcomRIL.java is gone, since telephony uses HIDL. libril is built from hardware/samsung with the gprimelte ril.h, whose SIM status layout matches this RIL.
* Camera: the wrapper is rebased on the 16.0 one and keeps the heatqlte settings (ZSL off, 720p video, front flip).
* Lights keep the heatqlte HAL that skips brightness 41 to 43.
* The heatqlte SELinux rules are not carried over. The common tree is permissive.
* Keystore uses the software keymaster, as on rossa.
* The boot image keeps the cm-14.1 load addresses.

## Known limits

* Emergency calls: 14.1 sent them with a Samsung-specific request (10001). 16.0 sends them as normal calls. Do not rely on this phone for emergency calls until that has been tested safely with your operator.
* NFC is off, as on the whole gprimelte family in 16.0.
* The FM, GPS and camera paths are untested.

## Before flashing

`tests/verify.py --images` checks both images for size, load addresses, board IDs and the Samsung trailer. That does not prove the phone will boot. Back up boot, recovery, system, data and EFS off the phone, keep stock firmware ready for Odin, and never write to EFS.

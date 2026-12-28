# demo_openamp

A series of demos and best practices for OpenAMP on the Toradex Verdin i.MX 8M Plus and the PHYTEC phyBOARD-Electra AM64x

[demo_rpmsg_am64](./demo_rpmsg_am64/README.md) is for the phyBOARD-Electra AM64x (PHYTEC).
The other demos and the instructions below are for the Verdin i.MX 8M Plus.

## References

- [Toradex Verdin i.MX 8M Plus](https://www.toradex.com/de/computer-on-modules/verdin-arm-family/nxp-imx-8m-plus)
- [Toradex Mallow carrier board](https://www.toradex.com/products/carrier-board/mallow-carrier-board)

## How to use

On torizon@verdin-imx8mp-08910183:~$

```bash
git clone https://github.com/yocto-openamp/demo_openamp
cd demo_openamp/app_emw
uv venv
. .venv/bin/activate
uv sync --all-extras
./run_0_codegeneration.sh
./run_1_build_full.sh
sudo bash ./run_2_start_gui.sh    # root: loads the firmware on the M7
```

Web GUI: It only listens on localhost of the board. On the PC
`ssh -L 8000:localhost:8000 torizon@verdin-imx8mp-08910183.local`, then open http://localhost:8000


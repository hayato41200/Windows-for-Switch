---
layout: page
title: Windows for Switch
titleTemplate: false
sidebar: false
---

<SimpleHome
  badge="Original Switch (unpatched) · Windows 11 Arm64"
  badge-link="/compatibility"
  title="Windows for Switch"
  lead="Run Windows 11 on the original Nintendo Switch. Everything goes on a microSD card, and the console's own storage is left alone."
  primary="Install it"
  primary-link="/install"
  secondary="Download the latest release"
  secondary-link="https://github.com/hayato41200/Windows-for-Switch-Drivers/releases/latest"
  heading="Guide"
  :cards="[
    { icon: 'install', title: 'Installation', details: 'What you need, making the SD card, the first start', link: '/install' },
    { icon: 'console', title: 'Compatibility', details: 'Which Switch models and Windows versions work', link: '/compatibility' },
    { icon: 'check', title: 'What works', details: 'Joy-Con, Wi-Fi, TV output, GPU, and what is still missing', link: '/features' },
    { icon: 'help', title: 'Help', details: 'Troubleshooting, FAQ, reporting a problem', link: '/faq' },
    { icon: 'chip', title: 'How it works', details: 'From power-on to Windows, the drivers, and drawing on the GPU', link: '/internals/boot' }
  ]"
  note="An experimental, unofficial personal project. Use it at your own risk. Not affiliated with Nintendo, Microsoft or NVIDIA. Windows and firmware are not included."
/>

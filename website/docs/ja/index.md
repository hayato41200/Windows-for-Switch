---
layout: page
title: Windows for Switch
titleTemplate: false
sidebar: false
---

<SimpleHome
  badge="初代 Switch（未対策）・Windows 11 Arm64"
  badge-link="/ja/compatibility"
  title="Windows for Switch"
  lead="初代 Nintendo Switch で Windows 11 を動かすプロジェクトです。必要なものは microSD に入れるので、本体の中身はそのままです。"
  primary="導入ガイドを読む"
  primary-link="/ja/install"
  secondary="最新版をダウンロード"
  secondary-link="https://github.com/hayato41200/Windows-for-Switch-Drivers/releases/latest"
  heading="ガイド"
  :cards="[
    { icon: 'install', title: '導入ガイド', details: '用意するもの、SD の作り方、最初の起動', link: '/ja/install' },
    { icon: 'console', title: '対応機種', details: '動く Switch と Windows の版', link: '/ja/compatibility' },
    { icon: 'check', title: 'できること', details: 'Joy-Con、Wi-Fi、テレビ出力、GPU と、まだできないこと', link: '/ja/features' },
    { icon: 'help', title: '困ったとき', details: 'トラブルの直し方、よくある質問、不具合の知らせ方', link: '/ja/faq' },
    { icon: 'chip', title: '内部の仕組み', details: '電源を入れてから Windows が出るまで、ドライバー、GPU で画面が出るまで', link: '/ja/internals/boot' }
  ]"
  note="実験的な、個人の非公式プロジェクトです。自己責任で使ってください。任天堂、Microsoft、NVIDIA とは関係ありません。Windows とファームウェアは配布していません。"
/>

# Changelog

## [0.1.0](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.20...jp2-to-image@v0.1.0) (2026-12-15)


### ⚠ BREAKING CHANGES

* the conversion now runs in-process on the calling thread instead of in a child process, failures are reported as Jp2ConversionError, and unsupported output formats are rejected with INVALID_ARGUMENT.

### Features

* replace native binaries with a WebAssembly build of OpenJPEG ([#139](https://github.com/lotharking/jpeg2000-node/issues/139)) ([96c3422](https://github.com/lotharking/jpeg2000-node/commit/96c3422e09cf91e90566fd11a7aeb7699cdff7e6))


### Bug Fixes

* bump @types/node from 18.19.86 to 24.0.3 in /lib ([#98](https://github.com/lotharking/jpeg2000-node/issues/98)) ([545e1c2](https://github.com/lotharking/jpeg2000-node/commit/545e1c23d0e21332dc2a3580378ebba94b860c45))
* bump @typescript-eslint/parser from 6.21.0 to 8.35.0 in /lib ([#96](https://github.com/lotharking/jpeg2000-node/issues/96)) ([b75618e](https://github.com/lotharking/jpeg2000-node/commit/b75618e769ef48e4b4118492747e286469128030))
* bump eslint from 8.57.1 to 9.30.0 in /lib ([#105](https://github.com/lotharking/jpeg2000-node/issues/105)) ([3f94ab9](https://github.com/lotharking/jpeg2000-node/commit/3f94ab9a92a94f874fe0eb930fc9ccf7083266bf))
* bump eslint-import-resolver-typescript from 3.10.1 to 4.4.3 in /lib ([#100](https://github.com/lotharking/jpeg2000-node/issues/100)) ([4a0c726](https://github.com/lotharking/jpeg2000-node/commit/4a0c726db4299f0374a1e9ba8dd6fdaadb879d00))
* bump eslint-plugin-import from 2.31.0 to 2.32.0 in /lib ([#99](https://github.com/lotharking/jpeg2000-node/issues/99)) ([566a019](https://github.com/lotharking/jpeg2000-node/commit/566a01900d20fcb9f54b39ae090473b5996c2120))
* bump eslint-plugin-prettier from 5.2.6 to 5.5.0 in /lib ([#97](https://github.com/lotharking/jpeg2000-node/issues/97)) ([855c358](https://github.com/lotharking/jpeg2000-node/commit/855c3586c22318f2a771d71d6edbec0377ceba88))
* bump eslint-plugin-prettier from 5.5.0 to 5.5.1 in /lib ([#102](https://github.com/lotharking/jpeg2000-node/issues/102)) ([5ce10cd](https://github.com/lotharking/jpeg2000-node/commit/5ce10cd5123ad157051418fc4f213455cc1d84e6))
* bump ts-jest from 29.3.2 to 29.4.0 in /lib ([#103](https://github.com/lotharking/jpeg2000-node/issues/103)) ([405e437](https://github.com/lotharking/jpeg2000-node/commit/405e4379ed84d3c18c85ea372574ec840821eea5))

## [0.0.20](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.19...jp2-to-image@v0.0.20) (2025-04-21)


### Bug Fixes

* ensure execution permissions using fs-extra ([#94](https://github.com/lotharking/jpeg2000-node/issues/94)) ([3ef7d34](https://github.com/lotharking/jpeg2000-node/commit/3ef7d3468fa0bc9548346db3fe7ebb213661d3d5))

## [0.0.19](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.18...jp2-to-image@v0.0.19) (2025-04-21)


### Bug Fixes

* simplifying image conversion ([#92](https://github.com/lotharking/jpeg2000-node/issues/92)) ([3805910](https://github.com/lotharking/jpeg2000-node/commit/38059101b97ff1ba3e6f499af339b5787a5850eb))

## [0.0.18](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.17...jp2-to-image@v0.0.18) (2025-04-21)


### Bug Fixes

* add permissions ([#90](https://github.com/lotharking/jpeg2000-node/issues/90)) ([09973df](https://github.com/lotharking/jpeg2000-node/commit/09973dfd8bccf7cfb6e1386d09320da976d98027))

## [0.0.17](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.16...jp2-to-image@v0.0.17) (2025-04-21)


### Bug Fixes

* add permissions ([#84](https://github.com/lotharking/jpeg2000-node/issues/84)) ([a6cf88b](https://github.com/lotharking/jpeg2000-node/commit/a6cf88b7d10f93f43a76c91310a3a2e93fec7281))
* add version ([#86](https://github.com/lotharking/jpeg2000-node/issues/86)) ([c9befd2](https://github.com/lotharking/jpeg2000-node/commit/c9befd2ebea0e27053d7c35abd5eb39476bb6ced))
* new version ([#88](https://github.com/lotharking/jpeg2000-node/issues/88)) ([81437fa](https://github.com/lotharking/jpeg2000-node/commit/81437fa66a8159a2d5fc00a69eac9e4cf5dd8527))

## [0.0.16](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.15...jp2-to-image@v0.0.16) (2025-04-19)


### Bug Fixes

* remove postinstall ([#81](https://github.com/lotharking/jpeg2000-node/issues/81)) ([74e0fdd](https://github.com/lotharking/jpeg2000-node/commit/74e0fdd8f7391b372b56898ed047275d4d8aa2a9))

## [0.0.15](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.14...jp2-to-image@v0.0.15) (2025-04-19)


### Bug Fixes

* update docs ([#72](https://github.com/lotharking/jpeg2000-node/issues/72)) ([5393889](https://github.com/lotharking/jpeg2000-node/commit/5393889b135350d67e4a196542e03676e5d851b9))
* upgrade version ([#74](https://github.com/lotharking/jpeg2000-node/issues/74)) ([54d10c8](https://github.com/lotharking/jpeg2000-node/commit/54d10c80a2c15a8c66dc51d74e6b93ea6e5c5acb))
* upgrade version ([#76](https://github.com/lotharking/jpeg2000-node/issues/76)) ([89ada10](https://github.com/lotharking/jpeg2000-node/commit/89ada102c4dbedb65b7e1bd251aa1d9913a74173))
* upgrade version ([#79](https://github.com/lotharking/jpeg2000-node/issues/79)) ([e5439da](https://github.com/lotharking/jpeg2000-node/commit/e5439da022b168524eab95f57d08557b641f8f7b))

## [0.0.14](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.13...jp2-to-image@v0.0.14) (2025-04-19)


### Features

* core - java to c migration ([#49](https://github.com/lotharking/jpeg2000-node/issues/49)) ([6d20cb7](https://github.com/lotharking/jpeg2000-node/commit/6d20cb7847e43b670f5736f06bc26a429b60c847))


### Bug Fixes

* update version ([#53](https://github.com/lotharking/jpeg2000-node/issues/53)) ([68d5836](https://github.com/lotharking/jpeg2000-node/commit/68d58360a3a44de37462a56be5f3fda58fd73679))
* update version ([#53](https://github.com/lotharking/jpeg2000-node/issues/53)) ([409b994](https://github.com/lotharking/jpeg2000-node/commit/409b9949c0b1ec1a1fd305b62df12329b6c7ed10))
* update version ([#53](https://github.com/lotharking/jpeg2000-node/issues/53)) ([#57](https://github.com/lotharking/jpeg2000-node/issues/57)) ([b69f8b9](https://github.com/lotharking/jpeg2000-node/commit/b69f8b9a76f4e93073543fa5c6c634e192878c82))
* update version ([#53](https://github.com/lotharking/jpeg2000-node/issues/53)) ([#59](https://github.com/lotharking/jpeg2000-node/issues/59)) ([d1c4701](https://github.com/lotharking/jpeg2000-node/commit/d1c4701a4c03389f94061e2837700130637b5e69))
* update version ([#63](https://github.com/lotharking/jpeg2000-node/issues/63)) ([caa3c52](https://github.com/lotharking/jpeg2000-node/commit/caa3c52545f72cb3335de7d171899fff819dc205))
* upgrade version ([#66](https://github.com/lotharking/jpeg2000-node/issues/66)) ([53d76b1](https://github.com/lotharking/jpeg2000-node/commit/53d76b17f8f97ddae5a6dfbf73d00d94769394e1))
* upgrade version ([#69](https://github.com/lotharking/jpeg2000-node/issues/69)) ([678b424](https://github.com/lotharking/jpeg2000-node/commit/678b4244d3a32ece069b8474b79d2eaf50415ba4))
* upload doc ([#55](https://github.com/lotharking/jpeg2000-node/issues/55)) ([d0ef8e1](https://github.com/lotharking/jpeg2000-node/commit/d0ef8e10b577861ebae1c4be54812e48abde33fe))

## [0.0.13](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.12...jp2-to-image@v0.0.13) (2025-04-04)


### Bug Fixes

* revert to class ([#47](https://github.com/lotharking/jpeg2000-node/issues/47)) ([f53c8a6](https://github.com/lotharking/jpeg2000-node/commit/f53c8a6d75441fb6225b8316857013cb51b6f0ba))

## [0.0.12](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.11...jp2-to-image@v0.0.12) (2025-04-04)


### Bug Fixes

* fixed dir location ([#45](https://github.com/lotharking/jpeg2000-node/issues/45)) ([fd2c794](https://github.com/lotharking/jpeg2000-node/commit/fd2c794a5a536e2605b3717cdec03a68fefb32c6))

## [0.0.11](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.10...jp2-to-image@v0.0.11) (2025-04-04)


### Bug Fixes

* reestructure search files ([#43](https://github.com/lotharking/jpeg2000-node/issues/43)) ([35d4df6](https://github.com/lotharking/jpeg2000-node/commit/35d4df6ca916dc6a164b4c5f998e39f9a7213c31))

## [0.0.10](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.9...jp2-to-image@v0.0.10) (2025-04-04)


### Bug Fixes

* search files over any dirs ([#41](https://github.com/lotharking/jpeg2000-node/issues/41)) ([2b96d73](https://github.com/lotharking/jpeg2000-node/commit/2b96d730f9e2b9e3efbf6b03cbe3ff52b09c29ea))

## [0.0.9](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.8...jp2-to-image@v0.0.9) (2025-04-04)


### Features

* migrate class to function ([#39](https://github.com/lotharking/jpeg2000-node/issues/39)) ([6f65061](https://github.com/lotharking/jpeg2000-node/commit/6f65061026359e9bbdddcf5a15c7a5f4c550bd55))

## [0.0.8](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.7...jp2-to-image@v0.0.8) (2025-03-27)


### Bug Fixes

* update docs ([#37](https://github.com/lotharking/jpeg2000-node/issues/37)) ([7487fba](https://github.com/lotharking/jpeg2000-node/commit/7487fbabb8a7a9a61278b27dcdd95ce28897f22b))

## [0.0.7](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.6...jp2-to-image@v0.0.7) (2025-03-27)


### Bug Fixes

* error on deployment ([#34](https://github.com/lotharking/jpeg2000-node/issues/34)) ([bf69d2a](https://github.com/lotharking/jpeg2000-node/commit/bf69d2a32111461d3262fa06e0febd8fff660408))

## [0.0.6](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.5...jp2-to-image@v0.0.6) (2025-03-27)


### Bug Fixes

* error on search bin files ([#32](https://github.com/lotharking/jpeg2000-node/issues/32)) ([98abb94](https://github.com/lotharking/jpeg2000-node/commit/98abb94d1886209639f9f271ac7b5651cdb1a43a))

## [0.0.5](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.4...jp2-to-image@v0.0.5) (2025-03-22)


### Bug Fixes

* re-structure the dependency ([#30](https://github.com/lotharking/jpeg2000-node/issues/30)) ([e93a0a6](https://github.com/lotharking/jpeg2000-node/commit/e93a0a6cc3a90140793f5e67533b5086645ecb4e))

## [0.0.4](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.3...jp2-to-image@v0.0.4) (2025-03-22)


### Bug Fixes

* reduce size library ([#28](https://github.com/lotharking/jpeg2000-node/issues/28)) ([502fc19](https://github.com/lotharking/jpeg2000-node/commit/502fc19baa829bce90027d614e906c3b745f6300))

## [0.0.3](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.2...jp2-to-image@v0.0.3) (2025-03-22)


### Bug Fixes

* resolve publish ([#19](https://github.com/lotharking/jpeg2000-node/issues/19)) ([42143a9](https://github.com/lotharking/jpeg2000-node/commit/42143a92bc0cdf2e2a45b2daa0f2bf7f5b386f17))
* solve problems ([#21](https://github.com/lotharking/jpeg2000-node/issues/21)) ([a4b99d0](https://github.com/lotharking/jpeg2000-node/commit/a4b99d0bea15477125ef0dbcf2b0c33f14d7a39b))
* solve publish problems ([#23](https://github.com/lotharking/jpeg2000-node/issues/23)) ([d5509ac](https://github.com/lotharking/jpeg2000-node/commit/d5509ac1eab42af03fb8775cb633ed9f54f22650))
* solve publish problems ([#26](https://github.com/lotharking/jpeg2000-node/issues/26)) ([2f8baf6](https://github.com/lotharking/jpeg2000-node/commit/2f8baf61f39df537c250dece2724f23f7852affe))

## [0.0.2](https://github.com/lotharking/jpeg2000-node/compare/jp2-to-image@v0.0.1...jp2-to-image@v0.0.2) (2025-03-22)


### Bug Fixes

* update docs add components ([#17](https://github.com/lotharking/jpeg2000-node/issues/17)) ([3959941](https://github.com/lotharking/jpeg2000-node/commit/39599419d300a0ed29cbffeb635f1d563b0804ae))

## 0.0.1 (2025-03-22)


### Features

* add linter ([a290e5d](https://github.com/lotharking/jpeg2000-node/commit/a290e5d7279b2aaf7b63ca6a0df9d74da5de0dcc))
* adjust node deploy ([9538c9f](https://github.com/lotharking/jpeg2000-node/commit/9538c9fe7c98f72067d84a206f304e34b318c9a2))


### Bug Fixes

* add quarkus-awt ([4479478](https://github.com/lotharking/jpeg2000-node/commit/447947882d0e1faa878ab93cb770b474d6e7710f))
* custom package json ([0927a67](https://github.com/lotharking/jpeg2000-node/commit/0927a679d8b9b91d24af6fa273b796b10815b7a3))
* format ([063c2c1](https://github.com/lotharking/jpeg2000-node/commit/063c2c17b1d5147435f7d836e884ee4003711136))
* move directory ([4fae074](https://github.com/lotharking/jpeg2000-node/commit/4fae074f253fd00d06fb3e8e64b105c34bf82db8))
* test ([82fcfae](https://github.com/lotharking/jpeg2000-node/commit/82fcfae9216596cbd68c91e62bb039e630ca3c12))
* test ([4909b65](https://github.com/lotharking/jpeg2000-node/commit/4909b65d7bd612c407be2dc4556612f1fa144780))
* test ([ca4ec7f](https://github.com/lotharking/jpeg2000-node/commit/ca4ec7f7b90a3f375bc9cd8577ee9f763ffcf76d))
* test ([1ca950e](https://github.com/lotharking/jpeg2000-node/commit/1ca950e81b612e49f19a7d9a79a8c661c5cde9ff))
* test version ([7206e1f](https://github.com/lotharking/jpeg2000-node/commit/7206e1ffc9c8e83e0121eb5f2a1deb0dba4fb880))
* update ([365c2ad](https://github.com/lotharking/jpeg2000-node/commit/365c2ad6bdf46e2339c1b32b4ae131234e31c197))
* update name ([b755389](https://github.com/lotharking/jpeg2000-node/commit/b755389f8aa0f7e942b446bae2d02ccb3a55f8be))
* update release ([ae84964](https://github.com/lotharking/jpeg2000-node/commit/ae84964c111d436a346686d2861e6d6961991454))
* validations ([2e21681](https://github.com/lotharking/jpeg2000-node/commit/2e21681f0dec8c7ae03ef53d4466d8c803e2389c))

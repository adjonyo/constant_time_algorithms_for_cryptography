#include <main/constants.h>

#include "fndsa_fft.h"

// Table of roots.
// The node number m of the tree of factors (1 is the root, the children of m are 2m and 2m + 1)
// is the factor x^len - w_m, where w_1 = -1, w_(2m) = sqrt(w_m) and w_(2m+1) = -sqrt(w_m);
// precisely w_m = exp(i pi t_m) with t_1 = 1, t_(2m) = t_m / 2, t_(2m+1) = t_m / 2 + 1.
// Only the left half of the tree (below the node 2, w_2 = i) is used, and only the w_m with an even index:
// the entry m of the table is w_(2m): its real part is fndsa_fft_roots[2m], its imaginary part fndsa_fft_roots[2m + 1].
// The entries 0 and 1 are not used.
// The values are the correctly rounded doubles, generated with a multi-precision computation.
static const fndsa_fpr_t fndsa_fft_roots[2 * FNDSA_FFT_ROOTS_COUNT] = {
    0x0000000000000000ull, 0x0000000000000000ull, 0x0000000000000000ull, 0x0000000000000000ull,
    0x3FE6A09E667F3BCDull, 0x3FE6A09E667F3BCDull, 0xBFE6A09E667F3BCDull, 0x3FE6A09E667F3BCDull,
    0x3FED906BCF328D46ull, 0x3FD87DE2A6AEA963ull, 0xBFD87DE2A6AEA963ull, 0x3FED906BCF328D46ull,
    0x3FD87DE2A6AEA963ull, 0x3FED906BCF328D46ull, 0xBFED906BCF328D46ull, 0x3FD87DE2A6AEA963ull,
    0x3FEF6297CFF75CB0ull, 0x3FC8F8B83C69A60Bull, 0xBFC8F8B83C69A60Bull, 0x3FEF6297CFF75CB0ull,
    0x3FE1C73B39AE68C8ull, 0x3FEA9B66290EA1A3ull, 0xBFEA9B66290EA1A3ull, 0x3FE1C73B39AE68C8ull,
    0x3FEA9B66290EA1A3ull, 0x3FE1C73B39AE68C8ull, 0xBFE1C73B39AE68C8ull, 0x3FEA9B66290EA1A3ull,
    0x3FC8F8B83C69A60Bull, 0x3FEF6297CFF75CB0ull, 0xBFEF6297CFF75CB0ull, 0x3FC8F8B83C69A60Bull,
    0x3FEFD88DA3D12526ull, 0x3FB917A6BC29B42Cull, 0xBFB917A6BC29B42Cull, 0x3FEFD88DA3D12526ull,
    0x3FE44CF325091DD6ull, 0x3FE8BC806B151741ull, 0xBFE8BC806B151741ull, 0x3FE44CF325091DD6ull,
    0x3FEC38B2F180BDB1ull, 0x3FDE2B5D3806F63Bull, 0xBFDE2B5D3806F63Bull, 0x3FEC38B2F180BDB1ull,
    0x3FD294062ED59F06ull, 0x3FEE9F4156C62DDAull, 0xBFEE9F4156C62DDAull, 0x3FD294062ED59F06ull,
    0x3FEE9F4156C62DDAull, 0x3FD294062ED59F06ull, 0xBFD294062ED59F06ull, 0x3FEE9F4156C62DDAull,
    0x3FDE2B5D3806F63Bull, 0x3FEC38B2F180BDB1ull, 0xBFEC38B2F180BDB1ull, 0x3FDE2B5D3806F63Bull,
    0x3FE8BC806B151741ull, 0x3FE44CF325091DD6ull, 0xBFE44CF325091DD6ull, 0x3FE8BC806B151741ull,
    0x3FB917A6BC29B42Cull, 0x3FEFD88DA3D12526ull, 0xBFEFD88DA3D12526ull, 0x3FB917A6BC29B42Cull,
    0x3FEFF621E3796D7Eull, 0x3FA91F65F10DD814ull, 0xBFA91F65F10DD814ull, 0x3FEFF621E3796D7Eull,
    0x3FE57D69348CECA0ull, 0x3FE7B5DF226AAFAFull, 0xBFE7B5DF226AAFAFull, 0x3FE57D69348CECA0ull,
    0x3FECED7AF43CC773ull, 0x3FDB5D1009E15CC0ull, 0xBFDB5D1009E15CC0ull, 0x3FECED7AF43CC773ull,
    0x3FD58F9A75AB1FDDull, 0x3FEE212104F686E5ull, 0xBFEE212104F686E5ull, 0x3FD58F9A75AB1FDDull,
    0x3FEF0A7EFB9230D7ull, 0x3FCF19F97B215F1Bull, 0xBFCF19F97B215F1Bull, 0x3FEF0A7EFB9230D7ull,
    0x3FE073879922FFEEull, 0x3FEB728345196E3Eull, 0xBFEB728345196E3Eull, 0x3FE073879922FFEEull,
    0x3FE9B3E047F38741ull, 0x3FE30FF7FCE17035ull, 0xBFE30FF7FCE17035ull, 0x3FE9B3E047F38741ull,
    0x3FC2C8106E8E613Aull, 0x3FEFA7557F08A517ull, 0xBFEFA7557F08A517ull, 0x3FC2C8106E8E613Aull,
    0x3FEFA7557F08A517ull, 0x3FC2C8106E8E613Aull, 0xBFC2C8106E8E613Aull, 0x3FEFA7557F08A517ull,
    0x3FE30FF7FCE17035ull, 0x3FE9B3E047F38741ull, 0xBFE9B3E047F38741ull, 0x3FE30FF7FCE17035ull,
    0x3FEB728345196E3Eull, 0x3FE073879922FFEEull, 0xBFE073879922FFEEull, 0x3FEB728345196E3Eull,
    0x3FCF19F97B215F1Bull, 0x3FEF0A7EFB9230D7ull, 0xBFEF0A7EFB9230D7ull, 0x3FCF19F97B215F1Bull,
    0x3FEE212104F686E5ull, 0x3FD58F9A75AB1FDDull, 0xBFD58F9A75AB1FDDull, 0x3FEE212104F686E5ull,
    0x3FDB5D1009E15CC0ull, 0x3FECED7AF43CC773ull, 0xBFECED7AF43CC773ull, 0x3FDB5D1009E15CC0ull,
    0x3FE7B5DF226AAFAFull, 0x3FE57D69348CECA0ull, 0xBFE57D69348CECA0ull, 0x3FE7B5DF226AAFAFull,
    0x3FA91F65F10DD814ull, 0x3FEFF621E3796D7Eull, 0xBFEFF621E3796D7Eull, 0x3FA91F65F10DD814ull,
    0x3FEFFD886084CD0Dull, 0x3F992155F7A3667Eull, 0xBF992155F7A3667Eull, 0x3FEFFD886084CD0Dull,
    0x3FE610B7551D2CDFull, 0x3FE72D0837EFFF96ull, 0xBFE72D0837EFFF96ull, 0x3FE610B7551D2CDFull,
    0x3FED4134D14DC93Aull, 0x3FD9EF7943A8ED8Aull, 0xBFD9EF7943A8ED8Aull, 0x3FED4134D14DC93Aull,
    0x3FD7088530FA459Full, 0x3FEDDB13B6CCC23Cull, 0xBFEDDB13B6CCC23Cull, 0x3FD7088530FA459Full,
    0x3FEF38F3AC64E589ull, 0x3FCC0B826A7E4F63ull, 0xBFCC0B826A7E4F63ull, 0x3FEF38F3AC64E589ull,
    0x3FE11EB3541B4B23ull, 0x3FEB090A58150200ull, 0xBFEB090A58150200ull, 0x3FE11EB3541B4B23ull,
    0x3FEA29A7A0462782ull, 0x3FE26D054CDD12DFull, 0xBFE26D054CDD12DFull, 0x3FEA29A7A0462782ull,
    0x3FC5E214448B3FC6ull, 0x3FEF8764FA714BA9ull, 0xBFEF8764FA714BA9ull, 0x3FC5E214448B3FC6ull,
    0x3FEFC26470E19FD3ull, 0x3FBF564E56A9730Eull, 0xBFBF564E56A9730Eull, 0x3FEFC26470E19FD3ull,
    0x3FE3AFFA292050B9ull, 0x3FE93A22499263FBull, 0xBFE93A22499263FBull, 0x3FE3AFFA292050B9ull,
    0x3FEBD7C0AC6F952Aull, 0x3FDF8BA4DBF89ABAull, 0xBFDF8BA4DBF89ABAull, 0x3FEBD7C0AC6F952Aull,
    0x3FD111D262B1F677ull, 0x3FEED740E7684963ull, 0xBFEED740E7684963ull, 0x3FD111D262B1F677ull,
    0x3FEE6288EC48E112ull, 0x3FD4135C94176601ull, 0xBFD4135C94176601ull, 0x3FEE6288EC48E112ull,
    0x3FDCC66E9931C45Eull, 0x3FEC954B213411F5ull, 0xBFEC954B213411F5ull, 0x3FDCC66E9931C45Eull,
    0x3FE83B0E0BFF976Eull, 0x3FE4E6CABBE3E5E9ull, 0xBFE4E6CABBE3E5E9ull, 0x3FE83B0E0BFF976Eull,
    0x3FB2D52092CE19F6ull, 0x3FEFE9CDAD01883Aull, 0xBFEFE9CDAD01883Aull, 0x3FB2D52092CE19F6ull,
    0x3FEFE9CDAD01883Aull, 0x3FB2D52092CE19F6ull, 0xBFB2D52092CE19F6ull, 0x3FEFE9CDAD01883Aull,
    0x3FE4E6CABBE3E5E9ull, 0x3FE83B0E0BFF976Eull, 0xBFE83B0E0BFF976Eull, 0x3FE4E6CABBE3E5E9ull,
    0x3FEC954B213411F5ull, 0x3FDCC66E9931C45Eull, 0xBFDCC66E9931C45Eull, 0x3FEC954B213411F5ull,
    0x3FD4135C94176601ull, 0x3FEE6288EC48E112ull, 0xBFEE6288EC48E112ull, 0x3FD4135C94176601ull,
    0x3FEED740E7684963ull, 0x3FD111D262B1F677ull, 0xBFD111D262B1F677ull, 0x3FEED740E7684963ull,
    0x3FDF8BA4DBF89ABAull, 0x3FEBD7C0AC6F952Aull, 0xBFEBD7C0AC6F952Aull, 0x3FDF8BA4DBF89ABAull,
    0x3FE93A22499263FBull, 0x3FE3AFFA292050B9ull, 0xBFE3AFFA292050B9ull, 0x3FE93A22499263FBull,
    0x3FBF564E56A9730Eull, 0x3FEFC26470E19FD3ull, 0xBFEFC26470E19FD3ull, 0x3FBF564E56A9730Eull,
    0x3FEF8764FA714BA9ull, 0x3FC5E214448B3FC6ull, 0xBFC5E214448B3FC6ull, 0x3FEF8764FA714BA9ull,
    0x3FE26D054CDD12DFull, 0x3FEA29A7A0462782ull, 0xBFEA29A7A0462782ull, 0x3FE26D054CDD12DFull,
    0x3FEB090A58150200ull, 0x3FE11EB3541B4B23ull, 0xBFE11EB3541B4B23ull, 0x3FEB090A58150200ull,
    0x3FCC0B826A7E4F63ull, 0x3FEF38F3AC64E589ull, 0xBFEF38F3AC64E589ull, 0x3FCC0B826A7E4F63ull,
    0x3FEDDB13B6CCC23Cull, 0x3FD7088530FA459Full, 0xBFD7088530FA459Full, 0x3FEDDB13B6CCC23Cull,
    0x3FD9EF7943A8ED8Aull, 0x3FED4134D14DC93Aull, 0xBFED4134D14DC93Aull, 0x3FD9EF7943A8ED8Aull,
    0x3FE72D0837EFFF96ull, 0x3FE610B7551D2CDFull, 0xBFE610B7551D2CDFull, 0x3FE72D0837EFFF96ull,
    0x3F992155F7A3667Eull, 0x3FEFFD886084CD0Dull, 0xBFEFFD886084CD0Dull, 0x3F992155F7A3667Eull,
    0x3FEFFF62169B92DBull, 0x3F8921D1FCDEC784ull, 0xBF8921D1FCDEC784ull, 0x3FEFFF62169B92DBull,
    0x3FE6591925F0783Dull, 0x3FE6E74454EAA8AFull, 0xBFE6E74454EAA8AFull, 0x3FE6591925F0783Dull,
    0x3FED696173C9E68Bull, 0x3FD9372A63BC93D7ull, 0xBFD9372A63BC93D7ull, 0x3FED696173C9E68Bull,
    0x3FD7C3A9311DCCE7ull, 0x3FEDB6526238A09Bull, 0xBFEDB6526238A09Bull, 0x3FD7C3A9311DCCE7ull,
    0x3FEF4E603B0B2F2Dull, 0x3FCA82A025B00451ull, 0xBFCA82A025B00451ull, 0x3FEF4E603B0B2F2Dull,
    0x3FE1734D63DEDB49ull, 0x3FEAD2BC9E21D511ull, 0xBFEAD2BC9E21D511ull, 0x3FE1734D63DEDB49ull,
    0x3FEA63091B02FAE2ull, 0x3FE21A799933EB59ull, 0xBFE21A799933EB59ull, 0x3FEA63091B02FAE2ull,
    0x3FC76DD9DE50BF31ull, 0x3FEF7599A3A12077ull, 0xBFEF7599A3A12077ull, 0x3FC76DD9DE50BF31ull,
    0x3FEFCE15FD6DA67Bull, 0x3FBC3785C79EC2D5ull, 0xBFBC3785C79EC2D5ull, 0x3FEFCE15FD6DA67Bull,
    0x3FE3FED9534556D4ull, 0x3FE8FBCCA3EF940Dull, 0xBFE8FBCCA3EF940Dull, 0x3FE3FED9534556D4ull,
    0x3FEC08C426725549ull, 0x3FDEDC1952EF78D6ull, 0xBFDEDC1952EF78D6ull, 0x3FEC08C426725549ull,
    0x3FD1D3443F4CDB3Eull, 0x3FEEBBD8C8DF0B74ull, 0xBFEEBBD8C8DF0B74ull, 0x3FD1D3443F4CDB3Eull,
    0x3FEE817BAB4CD10Dull, 0x3FD35410C2E18152ull, 0xBFD35410C2E18152ull, 0x3FEE817BAB4CD10Dull,
    0x3FDD79775B86E389ull, 0x3FEC678B3488739Bull, 0xBFEC678B3488739Bull, 0x3FDD79775B86E389ull,
    0x3FE87C400FBA2EBFull, 0x3FE49A449B9B0939ull, 0xBFE49A449B9B0939ull, 0x3FE87C400FBA2EBFull,
    0x3FB5F6D00A9AA419ull, 0x3FEFE1CAFCBD5B09ull, 0xBFEFE1CAFCBD5B09ull, 0x3FB5F6D00A9AA419ull,
    0x3FEFF095658E71ADull, 0x3FAF656E79F820E0ull, 0xBFAF656E79F820E0ull, 0x3FEFF095658E71ADull,
    0x3FE5328292A35596ull, 0x3FE7F8ECE3571771ull, 0xBFE7F8ECE3571771ull, 0x3FE5328292A35596ull,
    0x3FECC1F0F3FCFC5Cull, 0x3FDC1249D8011EE7ull, 0xBFDC1249D8011EE7ull, 0x3FECC1F0F3FCFC5Cull,
    0x3FD4D1E24278E76Aull, 0x3FEE426A4B2BC17Eull, 0xBFEE426A4B2BC17Eull, 0x3FD4D1E24278E76Aull,
    0x3FEEF178A3E473C2ull, 0x3FD04FB80E37FDAEull, 0xBFD04FB80E37FDAEull, 0x3FEEF178A3E473C2ull,
    0x3FE01CFC874C3EB7ull, 0x3FEBA5AA673590D2ull, 0xBFEBA5AA673590D2ull, 0x3FE01CFC874C3EB7ull,
    0x3FE9777EF4C7D742ull, 0x3FE36058B10659F3ull, 0xBFE36058B10659F3ull, 0x3FE9777EF4C7D742ull,
    0x3FC139F0CEDAF577ull, 0x3FEFB5797195D741ull, 0xBFEFB5797195D741ull, 0x3FC139F0CEDAF577ull,
    0x3FEF97F924C9099Bull, 0x3FC45576B1293E5Aull, 0xBFC45576B1293E5Aull, 0x3FEF97F924C9099Bull,
    0x3FE2BEDB25FAF3EAull, 0x3FE9EF43EF29AF94ull, 0xBFE9EF43EF29AF94ull, 0x3FE2BEDB25FAF3EAull,
    0x3FEB3E4D3EF55712ull, 0x3FE0C9704D5D898Full, 0xBFE0C9704D5D898Full, 0x3FEB3E4D3EF55712ull,
    0x3FCD934FE5454311ull, 0x3FEF2252F7763ADAull, 0xBFEF2252F7763ADAull, 0x3FCD934FE5454311ull,
    0x3FEDFEAE622DBE2Bull, 0x3FD64C7DDD3F27C6ull, 0xBFD64C7DDD3F27C6ull, 0x3FEDFEAE622DBE2Bull,
    0x3FDAA6C82B6D3FCAull, 0x3FED17E7743E35DCull, 0xBFED17E7743E35DCull, 0x3FDAA6C82B6D3FCAull,
    0x3FE771E75F037261ull, 0x3FE5C77BBE65018Cull, 0xBFE5C77BBE65018Cull, 0x3FE771E75F037261ull,
    0x3FA2D865759455CDull, 0x3FEFFA72EFFEF75Dull, 0xBFEFFA72EFFEF75Dull, 0x3FA2D865759455CDull,
    0x3FEFFA72EFFEF75Dull, 0x3FA2D865759455CDull, 0xBFA2D865759455CDull, 0x3FEFFA72EFFEF75Dull,
    0x3FE5C77BBE65018Cull, 0x3FE771E75F037261ull, 0xBFE771E75F037261ull, 0x3FE5C77BBE65018Cull,
    0x3FED17E7743E35DCull, 0x3FDAA6C82B6D3FCAull, 0xBFDAA6C82B6D3FCAull, 0x3FED17E7743E35DCull,
    0x3FD64C7DDD3F27C6ull, 0x3FEDFEAE622DBE2Bull, 0xBFEDFEAE622DBE2Bull, 0x3FD64C7DDD3F27C6ull,
    0x3FEF2252F7763ADAull, 0x3FCD934FE5454311ull, 0xBFCD934FE5454311ull, 0x3FEF2252F7763ADAull,
    0x3FE0C9704D5D898Full, 0x3FEB3E4D3EF55712ull, 0xBFEB3E4D3EF55712ull, 0x3FE0C9704D5D898Full,
    0x3FE9EF43EF29AF94ull, 0x3FE2BEDB25FAF3EAull, 0xBFE2BEDB25FAF3EAull, 0x3FE9EF43EF29AF94ull,
    0x3FC45576B1293E5Aull, 0x3FEF97F924C9099Bull, 0xBFEF97F924C9099Bull, 0x3FC45576B1293E5Aull,
    0x3FEFB5797195D741ull, 0x3FC139F0CEDAF577ull, 0xBFC139F0CEDAF577ull, 0x3FEFB5797195D741ull,
    0x3FE36058B10659F3ull, 0x3FE9777EF4C7D742ull, 0xBFE9777EF4C7D742ull, 0x3FE36058B10659F3ull,
    0x3FEBA5AA673590D2ull, 0x3FE01CFC874C3EB7ull, 0xBFE01CFC874C3EB7ull, 0x3FEBA5AA673590D2ull,
    0x3FD04FB80E37FDAEull, 0x3FEEF178A3E473C2ull, 0xBFEEF178A3E473C2ull, 0x3FD04FB80E37FDAEull,
    0x3FEE426A4B2BC17Eull, 0x3FD4D1E24278E76Aull, 0xBFD4D1E24278E76Aull, 0x3FEE426A4B2BC17Eull,
    0x3FDC1249D8011EE7ull, 0x3FECC1F0F3FCFC5Cull, 0xBFECC1F0F3FCFC5Cull, 0x3FDC1249D8011EE7ull,
    0x3FE7F8ECE3571771ull, 0x3FE5328292A35596ull, 0xBFE5328292A35596ull, 0x3FE7F8ECE3571771ull,
    0x3FAF656E79F820E0ull, 0x3FEFF095658E71ADull, 0xBFEFF095658E71ADull, 0x3FAF656E79F820E0ull,
    0x3FEFE1CAFCBD5B09ull, 0x3FB5F6D00A9AA419ull, 0xBFB5F6D00A9AA419ull, 0x3FEFE1CAFCBD5B09ull,
    0x3FE49A449B9B0939ull, 0x3FE87C400FBA2EBFull, 0xBFE87C400FBA2EBFull, 0x3FE49A449B9B0939ull,
    0x3FEC678B3488739Bull, 0x3FDD79775B86E389ull, 0xBFDD79775B86E389ull, 0x3FEC678B3488739Bull,
    0x3FD35410C2E18152ull, 0x3FEE817BAB4CD10Dull, 0xBFEE817BAB4CD10Dull, 0x3FD35410C2E18152ull,
    0x3FEEBBD8C8DF0B74ull, 0x3FD1D3443F4CDB3Eull, 0xBFD1D3443F4CDB3Eull, 0x3FEEBBD8C8DF0B74ull,
    0x3FDEDC1952EF78D6ull, 0x3FEC08C426725549ull, 0xBFEC08C426725549ull, 0x3FDEDC1952EF78D6ull,
    0x3FE8FBCCA3EF940Dull, 0x3FE3FED9534556D4ull, 0xBFE3FED9534556D4ull, 0x3FE8FBCCA3EF940Dull,
    0x3FBC3785C79EC2D5ull, 0x3FEFCE15FD6DA67Bull, 0xBFEFCE15FD6DA67Bull, 0x3FBC3785C79EC2D5ull,
    0x3FEF7599A3A12077ull, 0x3FC76DD9DE50BF31ull, 0xBFC76DD9DE50BF31ull, 0x3FEF7599A3A12077ull,
    0x3FE21A799933EB59ull, 0x3FEA63091B02FAE2ull, 0xBFEA63091B02FAE2ull, 0x3FE21A799933EB59ull,
    0x3FEAD2BC9E21D511ull, 0x3FE1734D63DEDB49ull, 0xBFE1734D63DEDB49ull, 0x3FEAD2BC9E21D511ull,
    0x3FCA82A025B00451ull, 0x3FEF4E603B0B2F2Dull, 0xBFEF4E603B0B2F2Dull, 0x3FCA82A025B00451ull,
    0x3FEDB6526238A09Bull, 0x3FD7C3A9311DCCE7ull, 0xBFD7C3A9311DCCE7ull, 0x3FEDB6526238A09Bull,
    0x3FD9372A63BC93D7ull, 0x3FED696173C9E68Bull, 0xBFED696173C9E68Bull, 0x3FD9372A63BC93D7ull,
    0x3FE6E74454EAA8AFull, 0x3FE6591925F0783Dull, 0xBFE6591925F0783Dull, 0x3FE6E74454EAA8AFull,
    0x3F8921D1FCDEC784ull, 0x3FEFFF62169B92DBull, 0xBFEFFF62169B92DBull, 0x3F8921D1FCDEC784ull,
    0x3FEFFFD8858E8A92ull, 0x3F7921F0FE670071ull, 0xBF7921F0FE670071ull, 0x3FEFFFD8858E8A92ull,
    0x3FE67CF78491AF10ull, 0x3FE6C40D73C18275ull, 0xBFE6C40D73C18275ull, 0x3FE67CF78491AF10ull,
    0x3FED7D0B02B8ECF9ull, 0x3FD8DAA52EC8A4B0ull, 0xBFD8DAA52EC8A4B0ull, 0x3FED7D0B02B8ECF9ull,
    0x3FD820E3B04EAAC4ull, 0x3FEDA383A9668988ull, 0xBFEDA383A9668988ull, 0x3FD820E3B04EAAC4ull,
    0x3FEF58A2B1789E84ull, 0x3FC9BDCBF2DC4366ull, 0xBFC9BDCBF2DC4366ull, 0x3FEF58A2B1789E84ull,
    0x3FE19D5A09F2B9B8ull, 0x3FEAB7325916C0D4ull, 0xBFEAB7325916C0D4ull, 0x3FE19D5A09F2B9B8ull,
    0x3FEA7F58529FE69Dull, 0x3FE1F0F08BBC861Bull, 0xBFE1F0F08BBC861Bull, 0x3FEA7F58529FE69Dull,
    0x3FC83366E89C64C6ull, 0x3FEF6C3F7DF5BBB7ull, 0xBFEF6C3F7DF5BBB7ull, 0x3FC83366E89C64C6ull,
    0x3FEFD37914220B84ull, 0x3FBAA7B724495C03ull, 0xBFBAA7B724495C03ull, 0x3FEFD37914220B84ull,
    0x3FE425FF178E6BB1ull, 0x3FE8DC45331698CCull, 0xBFE8DC45331698CCull, 0x3FE425FF178E6BB1ull,
    0x3FEC20DE3FA971B0ull, 0x3FDE83E0EAF85114ull, 0xBFDE83E0EAF85114ull, 0x3FEC20DE3FA971B0ull,
    0x3FD233BBABC3BB71ull, 0x3FEEADB2E8E7A88Eull, 0xBFEEADB2E8E7A88Eull, 0x3FD233BBABC3BB71ull,
    0x3FEE9084361DF7F2ull, 0x3FD2F422DAEC0387ull, 0xBFD2F422DAEC0387ull, 0x3FEE9084361DF7F2ull,
    0x3FDDD28F1481CC58ull, 0x3FEC5042012B6907ull, 0xBFEC5042012B6907ull, 0x3FDDD28F1481CC58ull,
    0x3FE89C7E9A4DD4AAull, 0x3FE473B51B987347ull, 0xBFE473B51B987347ull, 0x3FE89C7E9A4DD4AAull,
    0x3FB787586A5D5B21ull, 0x3FEFDD539FF1F456ull, 0xBFEFDD539FF1F456ull, 0x3FB787586A5D5B21ull,
    0x3FEFF3830F8D575Cull, 0x3FAC428D12C0D7E3ull, 0xBFAC428D12C0D7E3ull, 0x3FEFF3830F8D575Cull,
    0x3FE5581038975137ull, 0x3FE7D7836CC33DB2ull, 0xBFE7D7836CC33DB2ull, 0x3FE5581038975137ull,
    0x3FECD7D9898B32F6ull, 0x3FDBB7CF2304BD01ull, 0xBFDBB7CF2304BD01ull, 0x3FECD7D9898B32F6ull,
    0x3FD530D880AF3C24ull, 0x3FEE31EAE870CE25ull, 0xBFEE31EAE870CE25ull, 0x3FD530D880AF3C24ull,
    0x3FEEFE220C0B95ECull, 0x3FCFDCDC1ADFEDF9ull, 0xBFCFDCDC1ADFEDF9ull, 0x3FEEFE220C0B95ECull,
    0x3FE0485626AE221Aull, 0x3FEB8C38D27504E9ull, 0xBFEB8C38D27504E9ull, 0x3FE0485626AE221Aull,
    0x3FE995CF2ED80D22ull, 0x3FE338400D0C8E57ull, 0xBFE338400D0C8E57ull, 0x3FE995CF2ED80D22ull,
    0x3FC20116D4EC7BCFull, 0x3FEFAE8E8E46CFBBull, 0xBFEFAE8E8E46CFBBull, 0x3FC20116D4EC7BCFull,
    0x3FEF9FCE55ADB2C8ull, 0x3FC38EDBB0CD8D14ull, 0xBFC38EDBB0CD8D14ull, 0x3FEF9FCE55ADB2C8ull,
    0x3FE2E780E3E8EA17ull, 0x3FE9D1B1F5EA80D5ull, 0xBFE9D1B1F5EA80D5ull, 0x3FE2E780E3E8EA17ull,
    0x3FEB5889FE921405ull, 0x3FE09E907417C5E1ull, 0xBFE09E907417C5E1ull, 0x3FEB5889FE921405ull,
    0x3FCE56CA1E101A1Bull, 0x3FEF168F53F7205Dull, 0xBFEF168F53F7205Dull, 0x3FCE56CA1E101A1Bull,
    0x3FEE100CCA2980ACull, 0x3FD5EE27379EA693ull, 0xBFD5EE27379EA693ull, 0x3FEE100CCA2980ACull,
    0x3FDB020D6C7F4009ull, 0x3FED02D4FEB2BD92ull, 0xBFED02D4FEB2BD92ull, 0x3FDB020D6C7F4009ull,
    0x3FE79400574F55E5ull, 0x3FE5A28D2A5D7250ull, 0xBFE5A28D2A5D7250ull, 0x3FE79400574F55E5ull,
    0x3FA5FC00D290CD43ull, 0x3FEFF871DADB81DFull, 0xBFEFF871DADB81DFull, 0x3FA5FC00D290CD43ull,
    0x3FEFFC251DF1D3F8ull, 0x3F9F693731D1CF01ull, 0xBF9F693731D1CF01ull, 0x3FEFFC251DF1D3F8ull,
    0x3FE5EC3495837074ull, 0x3FE74F948DA8D28Dull, 0xBFE74F948DA8D28Dull, 0x3FE5EC3495837074ull,
    0x3FED2CB220E0EF9Full, 0x3FDA4B4127DEA1E5ull, 0xBFDA4B4127DEA1E5ull, 0x3FED2CB220E0EF9Full,
    0x3FD6AA9D7DC77E17ull, 0x3FEDED05F7DE47DAull, 0xBFEDED05F7DE47DAull, 0x3FD6AA9D7DC77E17ull,
    0x3FEF2DC9C9089A9Dull, 0x3FCCCF8CB312B286ull, 0xBFCCCF8CB312B286ull, 0x3FEF2DC9C9089A9Dull,
    0x3FE0F426BB2A8E7Eull, 0x3FEB23CD470013B4ull, 0xBFEB23CD470013B4ull, 0x3FE0F426BB2A8E7Eull,
    0x3FEA0C95EABAF937ull, 0x3FE2960727629CA8ull, 0xBFE2960727629CA8ull, 0x3FEA0C95EABAF937ull,
    0x3FC51BDF8597C5F2ull, 0x3FEF8FD5FFAE41DBull, 0xBFEF8FD5FFAE41DBull, 0x3FC51BDF8597C5F2ull,
    0x3FEFBC1617E44186ull, 0x3FC072A047BA831Dull, 0xBFC072A047BA831Dull, 0x3FEFBC1617E44186ull,
    0x3FE3884185DFEB22ull, 0x3FE958EFE48E6DD7ull, 0xBFE958EFE48E6DD7ull, 0x3FE3884185DFEB22ull,
    0x3FEBBED7C49380EAull, 0x3FDFE2F64BE71210ull, 0xBFDFE2F64BE71210ull, 0x3FEBBED7C49380EAull,
    0x3FD0B0D9CFDBDB90ull, 0x3FEEE482E25A9DBCull, 0xBFEEE482E25A9DBCull, 0x3FD0B0D9CFDBDB90ull,
    0x3FEE529F04729FFCull, 0x3FD472B8A5571054ull, 0xBFD472B8A5571054ull, 0x3FEE529F04729FFCull,
    0x3FDC6C7F4997000Bull, 0x3FECABC169A0B900ull, 0xBFECABC169A0B900ull, 0x3FDC6C7F4997000Bull,
    0x3FE81A1B33B57ACCull, 0x3FE50CC09F59A09Bull, 0xBFE50CC09F59A09Bull, 0x3FE81A1B33B57ACCull,
    0x3FB1440134D709B3ull, 0x3FEFED58ECB673C4ull, 0xBFEFED58ECB673C4ull, 0x3FB1440134D709B3ull,
    0x3FEFE5F3AF2E3940ull, 0x3FB4661179272096ull, 0xBFB4661179272096ull, 0x3FEFE5F3AF2E3940ull,
    0x3FE4C0A145EC0004ull, 0x3FE85BC51AE958CCull, 0xBFE85BC51AE958CCull, 0x3FE4C0A145EC0004ull,
    0x3FEC7E8E52233CF3ull, 0x3FDD2016E8E9DB5Bull, 0xBFDD2016E8E9DB5Bull, 0x3FEC7E8E52233CF3ull,
    0x3FD3B3CEFA0414B7ull, 0x3FEE7227DB6A9744ull, 0xBFEE7227DB6A9744ull, 0x3FD3B3CEFA0414B7ull,
    0x3FEEC9B2D3C3BF84ull, 0x3FD172A0D7765177ull, 0xBFD172A0D7765177ull, 0x3FEEC9B2D3C3BF84ull,
    0x3FDF3405963FD067ull, 0x3FEBF064E15377DDull, 0xBFEBF064E15377DDull, 0x3FDF3405963FD067ull,
    0x3FE91B166FD49DA2ull, 0x3FE3D78238C58344ull, 0xBFE3D78238C58344ull, 0x3FE91B166FD49DA2ull,
    0x3FBDC70ECBAE9FC9ull, 0x3FEFC8646CFEB721ull, 0xBFEFC8646CFEB721ull, 0x3FBDC70ECBAE9FC9ull,
    0x3FEF7EA629E63D6Eull, 0x3FC6A81304F64AB2ull, 0xBFC6A81304F64AB2ull, 0x3FEF7EA629E63D6Eull,
    0x3FE243D5FB98AC1Full, 0x3FEA4678C8119AC8ull, 0xBFEA4678C8119AC8ull, 0x3FE243D5FB98AC1Full,
    0x3FEAEE04B43C1474ull, 0x3FE14915AF336CEBull, 0xBFE14915AF336CEBull, 0x3FEAEE04B43C1474ull,
    0x3FCB4732EF3D6722ull, 0x3FEF43D085FF92DDull, 0xBFEF43D085FF92DDull, 0x3FCB4732EF3D6722ull,
    0x3FEDC8D7CB410260ull, 0x3FD766340F2418F6ull, 0xBFD766340F2418F6ull, 0x3FEDC8D7CB410260ull,
    0x3FD993716141BDFFull, 0x3FED556F52E93EB1ull, 0xBFED556F52E93EB1ull, 0x3FD993716141BDFFull,
    0x3FE70A42B3176D7Aull, 0x3FE63503A31C1BE9ull, 0xBFE63503A31C1BE9ull, 0x3FE70A42B3176D7Aull,
    0x3F92D936BBE30EFDull, 0x3FEFFE9CB44B51A1ull, 0xBFEFFE9CB44B51A1ull, 0x3F92D936BBE30EFDull
};

// Complex numbers

static void fndsa_fft_complex_add(fndsa_fpr_t *re, fndsa_fpr_t *im, fndsa_fpr_t a_re, fndsa_fpr_t a_im, fndsa_fpr_t b_re, fndsa_fpr_t b_im) {
    *re = fndsa_fpr_add(a_re, b_re);
    *im = fndsa_fpr_add(a_im, b_im);
}

static void fndsa_fft_complex_sub(fndsa_fpr_t *re, fndsa_fpr_t *im, fndsa_fpr_t a_re, fndsa_fpr_t a_im, fndsa_fpr_t b_re, fndsa_fpr_t b_im) {
    *re = fndsa_fpr_sub(a_re, b_re);
    *im = fndsa_fpr_sub(a_im, b_im);
}

static void fndsa_fft_complex_mul(fndsa_fpr_t *re, fndsa_fpr_t *im, fndsa_fpr_t a_re, fndsa_fpr_t a_im, fndsa_fpr_t b_re, fndsa_fpr_t b_im) {
    *re = fndsa_fpr_sub(fndsa_fpr_mul(a_re, b_re), fndsa_fpr_mul(a_im, b_im));
    *im = fndsa_fpr_add(fndsa_fpr_mul(a_re, b_im), fndsa_fpr_mul(a_im, b_re));
}

// Transforms

// On input, f contains n real coefficients. Reducing f modulo x^(n/2) - i gives the n / 2 complex coefficients
// f[j] + i f[j + n/2]: with the chosen layout this first step costs nothing.
// Then each level of the tree replaces c mod (x^len - w) by c mod (x^(len/2) - s) and c mod (x^(len/2) + s).
uint8_t fndsa_fft(fndsa_fpr_t *f, uint8_t logn) {
    uint16_t n = (uint16_t) (1u << logn), hn = n >> 1u, h;
    fndsa_fpr_t s_re, s_im, t_re, t_im;

    // count is the number of nodes of the current level; their numbers are 2 * count + k
    for (uint16_t len = hn, count = 1; len > 1; len >>= 1u, count <<= 1u) {
        h = len >> 1u;
        for (uint16_t k = 0; k < count; ++k) {
            s_re = fndsa_fft_roots[2u * (2u * count + k)];
            s_im = fndsa_fft_roots[2u * (2u * count + k) + 1u];
            for (uint16_t j = k * len; j < k * len + h; ++j) {
                fndsa_fft_complex_mul(&t_re, &t_im, f[j + h], f[j + h + hn], s_re, s_im);
                fndsa_fft_complex_sub(&f[j + h], &f[j + h + hn], f[j], f[j + hn], t_re, t_im);
                fndsa_fft_complex_add(&f[j], &f[j + hn], f[j], f[j + hn], t_re, t_im);
            }
        }
    }
    return SUCCESS;
}

// The levels are undone from the leaves to the root: c = ((a + b) / 2, (a - b) / (2 s)).
// Since |s| = 1, 1 / s = conj(s); the divisions by 2 are grouped in a final multiplication by 2 / n.
uint8_t fndsa_inverse_fft(fndsa_fpr_t *f, uint8_t logn) {
    uint16_t n = (uint16_t) (1u << logn), hn = n >> 1u, h;
    fndsa_fpr_t s_re, s_im, t_re, t_im, scale;

    for (uint16_t len = 2, count = hn >> 1u; len <= hn; len <<= 1u, count >>= 1u) {
        h = len >> 1u;
        for (uint16_t k = 0; k < count; ++k) {
            s_re = fndsa_fft_roots[2u * (2u * count + k)];
            s_im = fndsa_fpr_neg(fndsa_fft_roots[2u * (2u * count + k) + 1u]);
            for (uint16_t j = k * len; j < k * len + h; ++j) {
                fndsa_fft_complex_sub(&t_re, &t_im, f[j], f[j + hn], f[j + h], f[j + h + hn]);
                fndsa_fft_complex_add(&f[j], &f[j + hn], f[j], f[j + hn], f[j + h], f[j + h + hn]);
                fndsa_fft_complex_mul(&f[j + h], &f[j + h + hn], t_re, t_im, s_re, s_im);
            }
        }
    }
    if (logn > 1) {
        scale = fndsa_fpr_scaled(1, 1 - (int32_t) logn);
        for (uint16_t j = 0; j < n; ++j)
            f[j] = fndsa_fpr_mul(f[j], scale);
    }
    return SUCCESS;
}

// Value by value operations

uint8_t fndsa_fft_add(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn) {
    for (uint16_t j = 0; j < (1u << logn); ++j)
        a[j] = fndsa_fpr_add(a[j], b[j]);
    return SUCCESS;
}

uint8_t fndsa_fft_sub(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn) {
    for (uint16_t j = 0; j < (1u << logn); ++j)
        a[j] = fndsa_fpr_sub(a[j], b[j]);
    return SUCCESS;
}

uint8_t fndsa_fft_neg(fndsa_fpr_t *a, uint8_t logn) {
    for (uint16_t j = 0; j < (1u << logn); ++j)
        a[j] = fndsa_fpr_neg(a[j]);
    return SUCCESS;
}

uint8_t fndsa_fft_adjoint(fndsa_fpr_t *a, uint8_t logn) {
    // for n = 1 the polynomial is a real constant, equal to its adjoint
    for (uint16_t j = (uint16_t) ((1u << logn) >> 1u); j < (1u << logn) && logn > 0; ++j)
        a[j] = fndsa_fpr_neg(a[j]);
    return SUCCESS;
}

uint8_t fndsa_fft_mul(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn) {
    uint16_t hn = (uint16_t) ((1u << logn) >> 1u);

    if (logn == 0)
        a[0] = fndsa_fpr_mul(a[0], b[0]);
    for (uint16_t j = 0; j < hn; ++j)
        fndsa_fft_complex_mul(&a[j], &a[j + hn], a[j], a[j + hn], b[j], b[j + hn]);
    return SUCCESS;
}

uint8_t fndsa_fft_mul_adjoint(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn) {
    uint16_t hn = (uint16_t) ((1u << logn) >> 1u);

    if (logn == 0)
        a[0] = fndsa_fpr_mul(a[0], b[0]);
    for (uint16_t j = 0; j < hn; ++j)
        fndsa_fft_complex_mul(&a[j], &a[j + hn], a[j], a[j + hn], b[j], fndsa_fpr_neg(b[j + hn]));
    return SUCCESS;
}

uint8_t fndsa_fft_mul_constant(fndsa_fpr_t *a, fndsa_fpr_t c, uint8_t logn) {
    for (uint16_t j = 0; j < (1u << logn); ++j)
        a[j] = fndsa_fpr_mul(a[j], c);
    return SUCCESS;
}

uint8_t fndsa_fft_div_self_adjoint(fndsa_fpr_t *a, const fndsa_fpr_t *b, uint8_t logn) {
    uint16_t hn = (uint16_t) ((1u << logn) >> 1u);
    fndsa_fpr_t inverse;

    if (logn == 0)
        a[0] = fndsa_fpr_div(a[0], b[0]);
    for (uint16_t j = 0; j < hn; ++j) {
        inverse = fndsa_fpr_div(FNDSA_FPR_ONE, b[j]);
        a[j] = fndsa_fpr_mul(a[j], inverse);
        a[j + hn] = fndsa_fpr_mul(a[j + hn], inverse);
    }
    return SUCCESS;
}

// For each value: l10 = adj(g01) / g00 and d11 = g11 - l10 adj(l10) g00 = g11 - |g01|^2 / g00.
// g00 and g11 are self-adjoint: their values are real numbers, and their imaginary parts are not read.
uint8_t fndsa_fft_ldl(const fndsa_fpr_t *g00, fndsa_fpr_t *g01, fndsa_fpr_t *g11, uint8_t logn) {
    uint16_t hn = (uint16_t) ((1u << logn) >> 1u);
    fndsa_fpr_t inverse, mu_re, mu_im;

    for (uint16_t j = 0; j < hn; ++j) {
        inverse = fndsa_fpr_div(FNDSA_FPR_ONE, g00[j]);
        // mu = g01 / g00
        mu_re = fndsa_fpr_mul(g01[j], inverse);
        mu_im = fndsa_fpr_mul(g01[j + hn], inverse);
        // d11 = g11 - mu adj(g01), which is real
        g11[j] = fndsa_fpr_sub(g11[j], fndsa_fpr_add(fndsa_fpr_mul(mu_re, g01[j]), fndsa_fpr_mul(mu_im, g01[j + hn])));
        g11[j + hn] = FNDSA_FPR_ZERO;
        // l10 = adj(mu)
        g01[j] = mu_re;
        g01[j + hn] = fndsa_fpr_neg(mu_im);
    }
    return SUCCESS;
}

// If z and -z are the roots number 2k and 2k + 1, then
//   f0(z^2) = (f(z) + f(-z)) / 2    and    f1(z^2) = (f(z) - f(-z)) / (2 z),
// and z^2 is the root number k for the degree n / 2. The root z is the entry n / 2 + k of the table.
uint8_t fndsa_fft_split(fndsa_fpr_t *f0, fndsa_fpr_t *f1, const fndsa_fpr_t *f, uint8_t logn) {
    uint16_t n = (uint16_t) (1u << logn), hn = n >> 1u, qn = n >> 2u;
    fndsa_fpr_t t_re, t_im, u_re, u_im;

    if (logn == 1) {
        // f = f[0] + f[1] x is represented by f(i) = f[0] + i f[1]
        f0[0] = f[0];
        f1[0] = f[1];
    }
    for (uint16_t k = 0; k < qn; ++k) {
        fndsa_fft_complex_add(&t_re, &t_im, f[2 * k], f[2 * k + hn], f[2 * k + 1], f[2 * k + 1 + hn]);
        fndsa_fft_complex_sub(&u_re, &u_im, f[2 * k], f[2 * k + hn], f[2 * k + 1], f[2 * k + 1 + hn]);
        f0[k] = fndsa_fpr_half(t_re);
        f0[k + qn] = fndsa_fpr_half(t_im);
        // 1 / z = conj(z)
        fndsa_fft_complex_mul(&u_re, &u_im, u_re, u_im, fndsa_fft_roots[2u * (hn + k)], fndsa_fpr_neg(fndsa_fft_roots[2u * (hn + k) + 1u]));
        f1[k] = fndsa_fpr_half(u_re);
        f1[k + qn] = fndsa_fpr_half(u_im);
    }
    return SUCCESS;
}

// f(z) = f0(z^2) + z f1(z^2) and f(-z) = f0(z^2) - z f1(z^2)
uint8_t fndsa_fft_merge(fndsa_fpr_t *f, const fndsa_fpr_t *f0, const fndsa_fpr_t *f1, uint8_t logn) {
    uint16_t n = (uint16_t) (1u << logn), hn = n >> 1u, qn = n >> 2u;
    fndsa_fpr_t t_re, t_im;

    if (logn == 1) {
        f[0] = f0[0];
        f[1] = f1[0];
    }
    for (uint16_t k = 0; k < qn; ++k) {
        fndsa_fft_complex_mul(&t_re, &t_im, f1[k], f1[k + qn], fndsa_fft_roots[2u * (hn + k)], fndsa_fft_roots[2u * (hn + k) + 1u]);
        fndsa_fft_complex_add(&f[2 * k], &f[2 * k + hn], f0[k], f0[k + qn], t_re, t_im);
        fndsa_fft_complex_sub(&f[2 * k + 1], &f[2 * k + 1 + hn], f0[k], f0[k + qn], t_re, t_im);
    }
    return SUCCESS;
}

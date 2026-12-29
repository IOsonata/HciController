/* LM20 host test. Record the SDC operation selected by the HCI dispatcher. */
#include <assert.h>
#include <string.h>
#include "sdc_hci_cmd_le.h"
#include "sdc_hci_vs.h"
#include "hci_sdc_resources.h"
#include "sdc_stub.h"

void sdc_support_channel_sounding_initiator_role_central(void) {}
void sdc_support_channel_sounding_initiator_role_peripheral(void) {}
void sdc_support_channel_sounding_reflector_role_central(void) {}
void sdc_support_channel_sounding_reflector_role_peripheral(void) {}
void sdc_support_channel_sounding_mode3(void) {}
void sdc_support_channel_sounding_test(void) {}

bool HciSdcCfgSet(uint8_t, const sdc_cfg_t *)
{
	return true;
}

uint8_t sdc_hci_cmd_vs_dtm_command(const sdc_hci_cmd_vs_dtm_command_t *, void *, uint8_t *pLen)
{
	*pLen = 0U;
	g_SdcStub.LastCall = "sdc_hci_cmd_vs_dtm_command";
	g_SdcStub.Calls++;
	return g_SdcStub.NextStatus;
}

static uint8_t Record(const char *pName)
{
	g_SdcStub.LastCall = pName;
	g_SdcStub.Calls++;
	return g_SdcStub.NextStatus;
}

uint8_t sdc_hci_cmd_le_cs_read_local_supported_capabilities(sdc_hci_cmd_le_cs_read_local_supported_capabilities_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_read_remote_supported_capabilities(const sdc_hci_cmd_le_cs_read_remote_supported_capabilities_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities(const sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_t *,
		sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_security_enable(const sdc_hci_cmd_le_cs_security_enable_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_set_default_settings(const sdc_hci_cmd_le_cs_set_default_settings_t *,
		sdc_hci_cmd_le_cs_set_default_settings_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_read_remote_fae_table(const sdc_hci_cmd_le_cs_read_remote_fae_table_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_write_cached_remote_fae_table(const sdc_hci_cmd_le_cs_write_cached_remote_fae_table_t *,
		sdc_hci_cmd_le_cs_write_cached_remote_fae_table_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_create_config(const sdc_hci_cmd_le_cs_create_config_t *pParams)
{
	assert(pParams->cs_enhancements == 1U);
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_remove_config(const sdc_hci_cmd_le_cs_remove_config_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_set_channel_classification(const sdc_hci_cmd_le_cs_set_channel_classification_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_set_procedure_params(const sdc_hci_cmd_le_cs_set_procedure_params_t *,
		sdc_hci_cmd_le_cs_set_procedure_params_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_procedure_enable(const sdc_hci_cmd_le_cs_procedure_enable_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_test(const sdc_hci_cmd_le_cs_test_t *)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_test_end(void)
{
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_read_local_supported_capabilities_v2(sdc_hci_cmd_le_cs_read_local_supported_capabilities_v2_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	pReturn->t_ip2_ipt_times_supported = 0x1234;
	pReturn->t_sw_ipt_times_supported = 3U;
	pReturn->rtt_2m_aa_only_n = 4U;
	pReturn->rtt_2m_sounding_n = 5U;
	pReturn->rtt_2m_random_sequence_n = 6U;
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_v2(const sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_v2_t *pParams,
		sdc_hci_cmd_le_cs_write_cached_remote_supported_capabilities_v2_return_t *pReturn)
{
	assert(pParams->t_ip2_ipt_times_supported == 0x1234);
	assert(pParams->t_sw_ipt_times_supported == 3U);
	assert(pParams->rtt_2m_aa_only_n == 4U);
	assert(pParams->rtt_2m_sounding_n == 5U);
	assert(pParams->rtt_2m_random_sequence_n == 6U);
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_set_security_requirements(const sdc_hci_cmd_le_cs_set_security_requirements_t *,
		sdc_hci_cmd_le_cs_set_security_requirements_return_t *pReturn)
{
	memset(pReturn, 0x5A, sizeof(*pReturn));
	return Record(__func__);
}

uint8_t sdc_hci_cmd_le_cs_set_default_security_requirements(const sdc_hci_cmd_le_cs_set_default_security_requirements_t *)
{
	return Record(__func__);
}

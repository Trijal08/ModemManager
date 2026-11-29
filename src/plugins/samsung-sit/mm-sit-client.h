/* SPDX-License-Identifier: GPL-2.0-or-later */
/* Copyright (C) 2026 The ModemManager authors */

#ifndef MM_SIT_CLIENT_H
#define MM_SIT_CLIENT_H

#include "mm-port-serial-sit.h"
#include "mm-sit-boot-config.h"

/*
 * A data PDN the CP would not create, carrying the cause it gave. On this CP
 * the attach APN decides whether a data call can be created at all, so
 * whoever owns that choice has to hear about a refusal.
 */
#define MM_SIT_CLIENT_SIGNAL_DATA_PDN_REFUSED "data-pdn-refused"

#define MM_TYPE_SIT_CLIENT            (mm_sit_client_get_type ())
#define MM_SIT_CLIENT(obj)            (G_TYPE_CHECK_INSTANCE_CAST ((obj), MM_TYPE_SIT_CLIENT, MMSitClient))
#define MM_SIT_CLIENT_CLASS(klass)    (G_TYPE_CHECK_CLASS_CAST ((klass), MM_TYPE_SIT_CLIENT, MMSitClientClass))
#define MM_IS_SIT_CLIENT(obj)         (G_TYPE_CHECK_INSTANCE_TYPE ((obj), MM_TYPE_SIT_CLIENT))
#define MM_IS_SIT_CLIENT_CLASS(klass) (G_TYPE_CHECK_CLASS_TYPE ((klass), MM_TYPE_SIT_CLIENT))
#define MM_SIT_CLIENT_GET_CLASS(obj)  (G_TYPE_INSTANCE_GET_CLASS ((obj), MM_TYPE_SIT_CLIENT, MMSitClientClass))

typedef struct _MMSitClient        MMSitClient;
typedef struct _MMSitClientClass   MMSitClientClass;
typedef struct _MMSitClientPrivate MMSitClientPrivate;
typedef struct _MMSitCp MMSitCp;

struct _MMSitClient {
    GObject parent;
    MMSitClientPrivate *priv;
};

struct _MMSitClientClass {
    GObjectClass parent;
};

/* Where sit-proxy puts its per-port sockets, one per SIT device node. */
#define MM_SIT_PROXY_SOCKET_DIRECTORY "/run/sit-proxy"

GType        mm_sit_client_get_type   (void);
void mm_sit_client_set_stack (MMSitClient *self, MMSitCp *cp, guint stack);
guint mm_sit_client_get_stack (MMSitClient *self);
/* Own the device node directly. Nothing else can then use the port. */
MMSitClient *mm_sit_client_new        (const gchar *device);
/* Go through sit-proxy so debug tools can share the port, falling back to the
 * device node at open() time if the proxy is not there. */
MMSitClient *mm_sit_client_new_proxy  (const gchar *device);
MMSitClient *mm_sit_client_new_from_port (MMPortSerialSit *port);
const gchar *mm_sit_client_get_device (MMSitClient *self);
/* TRUE if this client actually ended up talking to sit-proxy. */
gboolean     mm_sit_client_is_proxied (MMSitClient *self);

/* sit-proxy's socket for the SIT device node @device (with or without /dev/). */
gchar       *mm_sit_proxy_socket_path (const gchar *device);

gboolean mm_sit_client_open    (MMSitClient  *self,
                                GError      **error);
void     mm_sit_client_close   (MMSitClient  *self);
void     mm_sit_client_invalidate_sim (MMSitClient *self);
gboolean mm_sit_client_is_open (MMSitClient  *self);
/*
 * What this device is, as resolved from the device tree and os-release for
 * SET_DEVICE_INFO. The SIP User-Agent wants the same facts, so it reads them
 * here rather than resolving them a second time. Any field may be NULL until
 * the boot configuration has run. Owned by the client.
 */
/* Whether this stack's boot sequence has finished; IMS provisioning waits for
 * it, the way stock does. */
gboolean mm_sit_client_boot_sequence_done     (MMSitClient *self);
void     mm_sit_client_set_boot_sequence_done (MMSitClient *self);

void     mm_sit_client_get_device_identity (MMSitClient  *self,
                                            const gchar **out_manufacturer,
                                            const gchar **out_model,
                                            const gchar **out_os_name,
                                            const gchar **out_os_version,
                                            const gchar **out_software_version);

/* Read one elementary file under a named application rather than the
 * subscription one; the ISIM's files are reachable no other way. */
void mm_sit_client_read_ef_for_aid (MMSitClient        *self,
                                    guint16             file_id,
                                    const guint8       *aid,
                                    gsize               aid_len,
                                    GCancellable       *cancellable,
                                    GAsyncReadyCallback callback,
                                    gpointer            user_data);

/* Whether the card carries an ISIM application (AID A000000087 1004). */
gboolean mm_sit_client_sim_has_isim (MMSitClient *self);

/* The home domain EF_DOMAIN names, or NULL. Owned by the client. */
const gchar *mm_sit_client_get_isim_domain (MMSitClient *self);

gboolean mm_sit_client_get_carrier_sim_info (MMSitClient         *self,
                                             MMSitCarrierSimInfo *out_info);
void     mm_sit_client_query_carrier_sim_info        (MMSitClient         *self,
                                                      GCancellable        *cancellable,
                                                      GAsyncReadyCallback  callback,
                                                      gpointer             user_data);
MMSitCarrierSimInfo *mm_sit_client_query_carrier_sim_info_finish (MMSitClient   *self,
                                                                  GAsyncResult  *res,
                                                                  GError       **error);
gboolean mm_sit_client_radio_state_trusted  (MMSitClient         *self);
void     mm_sit_client_assume_radio_state   (MMSitClient         *self);

/* The next request token. Public because AIMS frames are built outside this
 * client -- by a different codec -- but must share its token sequence, since
 * the CP matches responses on it across the whole port. */
guint16       mm_sit_client_next_token     (MMSitClient        *self);

void          mm_sit_client_command        (MMSitClient        *self,
                                            GByteArray         *request,
                                            guint32             timeout_seconds,
                                            GCancellable       *cancellable,
                                            GAsyncReadyCallback callback,
                                            gpointer            user_data);
void     mm_sit_client_send_indication (MMSitClient *self,
                                        GByteArray  *frame);

MMSitMessage *mm_sit_client_command_finish (MMSitClient        *self,
                                            GAsyncResult       *res,
                                            GError            **error);

void            mm_sit_client_get_radio_state        (MMSitClient        *self,
                                                       GCancellable       *cancellable,
                                                       GAsyncReadyCallback callback,
                                                       gpointer            user_data);
MMSitRadioState mm_sit_client_get_radio_state_finish (MMSitClient        *self,
                                                       GAsyncResult       *res,
                                                       GError            **error);
void            mm_sit_client_set_radio_state        (MMSitClient        *self,
                                                       MMSitRadioState     state,
                                                       GCancellable       *cancellable,
                                                       GAsyncReadyCallback callback,
                                                       gpointer            user_data);
gboolean        mm_sit_client_set_radio_state_finish (MMSitClient        *self,
                                                       GAsyncResult       *res,
                                                       GError            **error);

void     mm_sit_client_get_sim_status        (MMSitClient        *self,
                                              GCancellable       *cancellable,
                                              GAsyncReadyCallback callback,
                                              gpointer            user_data);
gboolean mm_sit_client_get_sim_status_finish (MMSitClient        *self,
                                              GAsyncResult       *res,
                                              MMSitSimStatus     *out_status,
                                              GError            **error);

/* Send one SMS part. 'smsc' may be NULL, which lets the CP use the service
 * centre the card configured. 'over_ims' picks the transport: the AIMS group
 * while IMS carries messages, the classic one otherwise. 'expect_more' marks
 * every part of a concatenated message but the last. */
void     mm_sit_client_send_sms                   (MMSitClient        *self,
                                                   const guint8       *smsc,
                                                   gsize               smsc_len,
                                                   const guint8       *tpdu,
                                                   gsize               tpdu_len,
                                                   gboolean            expect_more,
                                                   gboolean            over_ims,
                                                   GCancellable       *cancellable,
                                                   GAsyncReadyCallback callback,
                                                   gpointer            user_data);
gboolean mm_sit_client_send_sms_finish            (MMSitClient        *self,
                                                   GAsyncResult       *res,
                                                   guint32            *out_reference,
                                                   GError            **error);

/* Acknowledge a delivered message on the transport that carried it. The CP
 * holds the message until this is sent. */
void     mm_sit_client_ack_sms                    (MMSitClient        *self,
                                                   gboolean            over_ims,
                                                   GCancellable       *cancellable,
                                                   GAsyncReadyCallback callback,
                                                   gpointer            user_data);
gboolean mm_sit_client_ack_sms_finish             (MMSitClient        *self,
                                                   GAsyncResult       *res,
                                                   GError            **error);

/* Read one elementary file: GET_RESPONSE for its shape, then as many
 * READ_BINARY/READ_RECORD passes as it takes. 'path' is the chain of file ids
 * from the MF down to the file's parent. The result is the whole file, records
 * concatenated, with the geometry in *out_info so a caller can slice them; a
 * card refusal comes back as an error naming the status word. */
void     mm_sit_client_read_ef                    (MMSitClient        *self,
                                                   guint16             file_id,
                                                   const guint16      *path,
                                                   guint               path_len,
                                                   GCancellable       *cancellable,
                                                   GAsyncReadyCallback callback,
                                                   gpointer            user_data);
GBytes  *mm_sit_client_read_ef_finish             (MMSitClient        *self,
                                                   GAsyncResult       *res,
                                                   MMSitEfInfo        *out_info,
                                                   GError            **error);

void     mm_sit_client_get_sim_slot_status        (MMSitClient        *self,
                                                   GCancellable       *cancellable,
                                                   GAsyncReadyCallback callback,
                                                   gpointer            user_data);
gboolean mm_sit_client_get_sim_slot_status_finish (MMSitClient        *self,
                                                   GAsyncResult       *res,
                                                   MMSitSimSlotStatus *out_status,
                                                   GError            **error);

void     mm_sit_client_set_logical_slot_mapping        (MMSitClient                  *self,
                                                        const MMSitLogicalSlotMapping *mappings,
                                                        guint                         mapping_count,
                                                        GCancellable                 *cancellable,
                                                        GAsyncReadyCallback           callback,
                                                        gpointer                      user_data);
gboolean mm_sit_client_set_logical_slot_mapping_finish (MMSitClient                  *self,
                                                        GAsyncResult                 *res,
                                                        GError                      **error);

guint    mm_sit_client_registration_queries_in_flight (MMSitClient *self);

void     mm_sit_client_get_registration        (MMSitClient        *self,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
gboolean mm_sit_client_get_registration_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                MMSitRegistration  *out_registration,
                                                GError            **error);

/* CS-domain counterpart of mm_sit_client_get_registration(); without it the core
 * has no circuit-switched registration state at all. */
void     mm_sit_client_get_voice_registration        (MMSitClient        *self,
                                                      GCancellable       *cancellable,
                                                      GAsyncReadyCallback callback,
                                                      gpointer            user_data);
gboolean mm_sit_client_get_voice_registration_finish (MMSitClient        *self,
                                                      GAsyncResult       *res,
                                                      MMSitRegistration  *out_registration,
                                                      GError            **error);

/* Ask the CP to search for a network. Nothing else re-triggers a search once it
 * has fallen out of service. */
void     mm_sit_client_set_network_selection_auto        (MMSitClient        *self,
                                                          GCancellable       *cancellable,
                                                          GAsyncReadyCallback callback,
                                                          gpointer            user_data);
gboolean mm_sit_client_set_network_selection_auto_finish (MMSitClient        *self,
                                                          GAsyncResult       *res,
                                                          GError            **error);

void     mm_sit_client_set_network_selection_manual        (MMSitClient        *self,
                                                            const gchar        *plmn,
                                                            guint8              rat,
                                                            GCancellable       *cancellable,
                                                            GAsyncReadyCallback callback,
                                                            gpointer            user_data);
gboolean mm_sit_client_set_network_selection_manual_finish (MMSitClient        *self,
                                                            GAsyncResult       *res,
                                                            GError            **error);

/* Whether one facility (MM_SIT_FACILITY_*) is locked. Carries no retry counter:
 * the CP only reports remaining attempts in a PIN operation's response. */
void     mm_sit_client_get_facility_lock        (MMSitClient        *self,
                                                 guint8              facility,
                                                 GCancellable       *cancellable,
                                                 GAsyncReadyCallback callback,
                                                 gpointer            user_data);
/* How many applications the card named, and the facility query against one of
 * them; stock repeats the pair once per application. */
/*
 * Stock's UICC access-control probe: look for the GSMA access-rule applets by
 * AID, fall back to reading EF_DIR, and close the channel. Read-only, and it
 * always closes what it opened. Nothing is reported; it exists for parity.
 */
/* Read the elementary files stock reads at boot -- the largest volume gap in
 * the capture. Results are discarded; the traffic is the point. */
void     mm_sit_client_read_boot_efs                  (MMSitClient        *self,
                                                       GCancellable       *cancellable,
                                                       GAsyncReadyCallback callback,
                                                       gpointer            user_data);
gboolean mm_sit_client_read_boot_efs_finish           (MMSitClient        *self,
                                                       GAsyncResult       *res,
                                                       GError            **error);

void     mm_sit_client_probe_uicc_access_rules        (MMSitClient        *self,
                                                       GCancellable       *cancellable,
                                                       GAsyncReadyCallback callback,
                                                       gpointer            user_data);
gboolean mm_sit_client_probe_uicc_access_rules_finish (MMSitClient        *self,
                                                       GAsyncResult       *res,
                                                       GError            **error);

guint    mm_sit_client_get_aid_count (MMSitClient *self);
void     mm_sit_client_get_facility_lock_for_aid (MMSitClient        *self,
                                                  guint8              facility,
                                                  guint               aid_index,
                                                  GCancellable       *cancellable,
                                                  GAsyncReadyCallback callback,
                                                  gpointer            user_data);

gboolean mm_sit_client_get_facility_lock_finish (MMSitClient        *self,
                                                 GAsyncResult       *res,
                                                 gboolean           *out_locked,
                                                 GError            **error);

/* The radio generations the CP may use. Persisted by the CP across our
 * restarts, so the current value has to be read back. */
void     mm_sit_client_get_allowed_network_types        (MMSitClient        *self,
                                                         GCancellable       *cancellable,
                                                         GAsyncReadyCallback callback,
                                                         gpointer            user_data);
gboolean mm_sit_client_get_allowed_network_types_finish (MMSitClient        *self,
                                                         GAsyncResult       *res,
                                                         MMSitNetworkGenerations *out_generations,
                                                         GError            **error);

void     mm_sit_client_set_allowed_network_types        (MMSitClient        *self,
                                                         const MMSitNetworkGenerations *generations,
                                                         GCancellable       *cancellable,
                                                         GAsyncReadyCallback callback,
                                                         gpointer            user_data);
gboolean mm_sit_client_set_allowed_network_types_finish (MMSitClient        *self,
                                                         GAsyncResult       *res,
                                                         GError            **error);

/* Runs a PLMN search to completion and returns a GArray of MMSitScannedNetwork;
 * the CP has no "search done" message, so this settles once its result batches
 * stop arriving. */
void    mm_sit_client_scan_networks        (MMSitClient        *self,
                                            GCancellable       *cancellable,
                                            GAsyncReadyCallback callback,
                                            gpointer            user_data);
GArray *mm_sit_client_scan_networks_finish (MMSitClient        *self,
                                            GAsyncResult       *res,
                                            GError            **error);

void     mm_sit_client_get_operator        (MMSitClient        *self,
                                            GCancellable       *cancellable,
                                            GAsyncReadyCallback callback,
                                            gpointer            user_data);
gboolean mm_sit_client_get_operator_finish (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             MMSitOperator      *out_operator,
                                             GError            **error);

/* Reads the CP's cached NITZ. Fails with MM_CORE_ERROR_RETRY when the CP
 * answered but has no network time yet. */
void     mm_sit_client_get_network_time        (MMSitClient        *self,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
gboolean mm_sit_client_get_network_time_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                MMSitNitzTime      *out_time,
                                                GError            **error);

/* Tell the CP what the AP is, sent in the boot-config batch. Any argument may
 * be NULL, in which case the running system answers for it: the device-tree
 * model and compatible, and os-release. Must be called before the first
 * command, which is when the batch runs. */
void     mm_sit_client_set_device_info (MMSitClient *self,
                                        const gchar *model,
                                        const gchar *build,
                                        const gchar *codename,
                                        const gchar *sw_version,
                                        const gchar *cp_sw_version);

/* Reads which radio generations the modem has. */
void     mm_sit_client_get_radio_capability        (MMSitClient        *self,
                                                    GCancellable       *cancellable,
                                                    GAsyncReadyCallback callback,
                                                    gpointer            user_data);
gboolean mm_sit_client_get_radio_capability_finish (MMSitClient             *self,
                                                    GAsyncResult            *res,
                                                    MMSitNetworkGenerations *out_generations,
                                                    GError                 **error);

/* Per-RAT band lists (0x0730), and the LTE restriction setter (0x0731). Setting
 * is read-modify-write: the request carries the CP's own supported block back,
 * so it is always built from a fresh read. */
void     mm_sit_client_get_bands        (MMSitClient        *self,
                                         GCancellable       *cancellable,
                                         GAsyncReadyCallback callback,
                                         gpointer            user_data);
gboolean mm_sit_client_get_bands_finish (MMSitClient        *self,
                                         GAsyncResult       *res,
                                         MMSitBandMode      *out_bands,
                                         GError            **error);
/* 3GPP band numbers per RAT, as guint16; both empty lifts any restriction.
 * Everything not named is cleared. */
void     mm_sit_client_set_bands        (MMSitClient        *self,
                                         GArray             *lte,
                                         GArray             *wcdma,
                                         GCancellable       *cancellable,
                                         GAsyncReadyCallback callback,
                                         gpointer            user_data);
gboolean mm_sit_client_set_bands_finish (MMSitClient        *self,
                                         GAsyncResult       *res,
                                         GError            **error);

/* Reads the CP's version block: firmware build, hardware revision and the
 * baseband part. Fields the CP does not report come back empty. */
void     mm_sit_client_get_base_band_version        (MMSitClient        *self,
                                                     GCancellable       *cancellable,
                                                     GAsyncReadyCallback callback,
                                                     gpointer            user_data);
gboolean mm_sit_client_get_base_band_version_finish (MMSitClient          *self,
                                                     GAsyncResult         *res,
                                                     MMSitBaseBandVersion *out_version,
                                                     GError              **error);

/* Reads how the CP is currently choosing a network. */
void     mm_sit_client_get_network_selection_mode        (MMSitClient        *self,
                                                          GCancellable       *cancellable,
                                                          GAsyncReadyCallback callback,
                                                          gpointer            user_data);
gboolean mm_sit_client_get_network_selection_mode_finish (MMSitClient               *self,
                                                          GAsyncResult              *res,
                                                          MMSitNetworkSelectionMode *out_mode,
                                                          GError                   **error);

/* Reads the CP's own IMEI. Fails with MM_CORE_ERROR_NOT_FOUND when the CP
 * answered but the field is empty, which is what an unprovisioned board does. */
void    mm_sit_client_get_imei        (MMSitClient        *self,
                                       GCancellable       *cancellable,
                                       GAsyncReadyCallback callback,
                                       gpointer            user_data);
gchar  *mm_sit_client_get_imei_finish (MMSitClient        *self,
                                       GAsyncResult       *res,
                                       GError            **error);

void     mm_sit_client_get_signal        (MMSitClient        *self,
                                          GCancellable       *cancellable,
                                          GAsyncReadyCallback callback,
                                          gpointer            user_data);
gboolean mm_sit_client_get_signal_finish (MMSitClient        *self,
                                          GAsyncResult       *res,
                                          MMSitSignal        *out_signal,
                                          GError            **error);

void    mm_sit_client_get_cell_info        (MMSitClient        *self,
                                            GCancellable       *cancellable,
                                            GAsyncReadyCallback callback,
                                            gpointer            user_data);
/* Returns the LTE records; *out_nr_cells (optional, transfer full) receives the
 * NR ones from the same response, empty unless the CP is reporting NR in reach. */
GArray *mm_sit_client_get_cell_info_finish (MMSitClient        *self,
                                            GAsyncResult       *res,
                                            GArray            **out_nr_cells,
                                            GError            **error);

/* CS voice call control. Progress is reported out-of-band as
 * CALL_STATE_CHANGED indications, not in these responses. */
void     mm_sit_client_get_call_list        (MMSitClient        *self,
                                             GCancellable       *cancellable,
                                             GAsyncReadyCallback callback,
                                             gpointer            user_data);
GArray  *mm_sit_client_get_call_list_finish (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             GError            **error);

void     mm_sit_client_dial                 (MMSitClient        *self,
                                             const gchar        *number,
                                             GCancellable       *cancellable,
                                             GAsyncReadyCallback callback,
                                             gpointer            user_data);
gboolean mm_sit_client_dial_finish          (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             GError            **error);

void     mm_sit_client_answer               (MMSitClient        *self,
                                             GCancellable       *cancellable,
                                             GAsyncReadyCallback callback,
                                             gpointer            user_data);
gboolean mm_sit_client_answer_finish        (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             GError            **error);

/*
 * DTMF on a CS call, as the self-timed burst the CP implements: it carries the
 * digits and times each tone itself, so there is no release to pair with this.
 */
void     mm_sit_client_send_dtmf            (MMSitClient        *self,
                                             const gchar        *digits,
                                             GCancellable       *cancellable,
                                             GAsyncReadyCallback callback,
                                             gpointer            user_data);
gboolean mm_sit_client_send_dtmf_finish     (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             GError            **error);

void     mm_sit_client_hangup               (MMSitClient        *self,
                                             guint32             call_id,
                                             GCancellable       *cancellable,
                                             GAsyncReadyCallback callback,
                                             gpointer            user_data);
gboolean mm_sit_client_hangup_finish        (MMSitClient        *self,
                                             GAsyncResult       *res,
                                             GError            **error);

void     mm_sit_client_get_broadcast_config         (MMSitClient        *self,
                                                    GCancellable       *cancellable,
                                                    GAsyncReadyCallback callback,
                                                    gpointer            user_data);
gboolean mm_sit_client_get_broadcast_config_finish  (MMSitClient        *self,
                                                    GAsyncResult       *res,
                                                    MMSitBroadcastRange *out_ranges,
                                                    guint              *out_n_ranges,
                                                    GError            **error);
void     mm_sit_client_set_broadcast_config         (MMSitClient        *self,
                                                    guint16             mcc,
                                                    const MMSitBroadcastRange *ranges,
                                                    guint               n_ranges,
                                                    GCancellable       *cancellable,
                                                    GAsyncReadyCallback callback,
                                                    gpointer            user_data);
gboolean mm_sit_client_set_broadcast_config_finish  (MMSitClient        *self,
                                                    GAsyncResult       *res,
                                                    GError            **error);
void     mm_sit_client_set_broadcast_activation     (MMSitClient        *self,
                                                    gboolean            activate,
                                                    GCancellable       *cancellable,
                                                    GAsyncReadyCallback callback,
                                                    gpointer            user_data);
gboolean mm_sit_client_set_broadcast_activation_finish (MMSitClient     *self,
                                                    GAsyncResult       *res,
                                                    GError            **error);

void     mm_sit_client_set_indication_filter        (MMSitClient        *self,
                                                     guint32             filter,
                                                     GCancellable       *cancellable,
                                                     GAsyncReadyCallback callback,
                                                     gpointer            user_data);
gboolean mm_sit_client_set_indication_filter_finish (MMSitClient        *self,
                                                     GAsyncResult       *res,
                                                     GError            **error);

void     mm_sit_client_set_screen_state        (MMSitClient        *self,
                                                gboolean            screen_on,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
void     mm_sit_client_set_mobile_data_state        (MMSitClient         *self,
                                                    gboolean             enabled,
                                                    GCancellable        *cancellable,
                                                    GAsyncReadyCallback  callback,
                                                    gpointer             user_data);
gboolean mm_sit_client_set_mobile_data_state_finish (MMSitClient         *self,
                                                    GAsyncResult        *res,
                                                    GError             **error);
gboolean mm_sit_client_set_screen_state_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                GError            **error);

void     mm_sit_client_set_carrier_manifest        (MMSitClient        *self,
                                                    const gchar        *directory,
                                                    const guint8        sha1[MM_SIT_SHA1_LENGTH],
                                                    GCancellable       *cancellable,
                                                    GAsyncReadyCallback callback,
                                                    gpointer            user_data);
gboolean mm_sit_client_set_carrier_manifest_finish (MMSitClient        *self,
                                                    GAsyncResult       *res,
                                                    GError            **error);

void     mm_sit_client_send_boot_config        (MMSitClient        *self,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
gboolean mm_sit_client_send_boot_config_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                GError            **error);

/* The APN the CP attaches with. It takes effect at the *next* attach, not the
 * current one, so a caller changing it has to force a re-attach for it to mean
 * anything. */
void     mm_sit_client_set_initial_attach_apn        (MMSitClient        *self,
                                                      const gchar        *apn,
                                                      MMSitPdpType        pdp,
                                                      MMSitPdpType        roaming_pdp,
                                                      guint8              pcscf,
                                                      const MMSitApnAuth *auth,
                                                      GCancellable       *cancellable,
                                                      GAsyncReadyCallback callback,
                                                      gpointer            user_data);
gboolean mm_sit_client_set_initial_attach_apn_finish (MMSitClient        *self,
                                                      GAsyncResult       *res,
                                                      GError            **error);

/*
 * Register one data profile, without asking for a context.
 *
 * The CP will not match a URSP rule for an APN it was never given a profile
 * for, and refuses the request with MATCH_ALL_RULE_NOT_ALLOWED (2253), so the
 * carrier's whole list has to be registered before any one context is asked
 * for. The connect path registers the single profile it is about to use, which
 * is not enough on a network whose policy forbids the catch-all.
 *
 * A profile the CP has no use for is answered with status 2 and nothing else
 * happens; Android's own list draws the same answer for several entries, so a
 * rejection here is worth a debug line and no more.
 */
void     mm_sit_client_set_data_profile        (MMSitClient        *self,
                                                const gchar        *apn,
                                                MMSitPdpType        pdp,
                                                guint32             apn_types,
                                                guint32             bearers,
                                                const MMSitApnAuth *auth,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
/* The same, with the carrier's roaming protocol named separately. */
void     mm_sit_client_set_data_profile_roaming   (MMSitClient        *self,
                                                   const gchar        *apn,
                                                   MMSitPdpType        pdp,
                                                   MMSitPdpType        roaming_pdp,
                                                   guint32             apn_types,
                                                   guint32             bearers,
                                                   const MMSitApnAuth *auth,
                                                   GCancellable       *cancellable,
                                                   GAsyncReadyCallback callback,
                                                   gpointer            user_data);
gboolean mm_sit_client_set_data_profile_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                GError            **error);

/* 'pdp' is the address family to request; the CP may grant less, and the
 * resulting MMSitDataCall says which families actually came back. */
void     mm_sit_client_connect_data        (MMSitClient        *self,
                                            const gchar        *apn,
                                            MMSitPdpType        pdp,
                                            guint32             apn_types,
                                            const MMSitApnAuth *auth,
                                            GCancellable       *cancellable,
                                            GAsyncReadyCallback callback,
                                            gpointer            user_data);
gboolean mm_sit_client_connect_data_finish (MMSitClient        *self,
                                            GAsyncResult       *res,
                                            MMSitDataCall      *out_call,
                                            GError            **error);

/*
 * Activate one context and nothing else.
 *
 * mm_sit_client_connect_data() is the *bearer* path: it also selects the data
 * modem, writes profiles and pushes the attach APN, all of which belong to the
 * default context and none of which a second one wants repeated. The IMS PDN is
 * that second context, so it gets the bare request -- with a context id from
 * the same allocator, which is the part that must not be bypassed.
 */
/*
 * Replay the PRE_PDN block -- what stock sends between its last
 * data profile and its IMS context. Advisory throughout; it cannot fail.
 */
void     mm_sit_client_run_pdn_preamble        (MMSitClient        *self,
                                                GCancellable       *cancellable,
                                                GAsyncReadyCallback callback,
                                                gpointer            user_data);
gboolean mm_sit_client_run_pdn_preamble_finish (MMSitClient        *self,
                                                GAsyncResult       *res,
                                                GError            **error);

/* Build one boot-parity row; `mccmnc` supplies the one substitution the client
 * cannot make itself, and may be NULL. */
GByteArray *mm_sit_client_build_boot_request (MMSitClient              *self,
                                                const MMSitBootRequest *req,
                                                const gchar              *mccmnc,
                                                GError                  **error);

void     mm_sit_client_setup_data_call        (MMSitClient        *self,
                                               const gchar        *apn,
                                               MMSitPdpType        pdp,
                                               guint32             apn_types,
                                               guint32             bearers,
                                               GCancellable       *cancellable,
                                               GAsyncReadyCallback callback,
                                               gpointer            user_data);
gboolean mm_sit_client_setup_data_call_finish (MMSitClient        *self,
                                               GAsyncResult       *res,
                                               MMSitDataCall      *out_call,
                                               GError            **error);

void     mm_sit_client_disconnect_data        (MMSitClient        *self,
                                               guint8              cid,
                                               GCancellable       *cancellable,
                                               GAsyncReadyCallback callback,
                                               gpointer            user_data);
gboolean mm_sit_client_disconnect_data_finish (MMSitClient        *self,
                                               GAsyncResult       *res,
                                               GError            **error);

void     mm_sit_client_send_ussd               (MMSitClient        *self,
                                               const gchar        *ussd,
                                               GCancellable       *cancellable,
                                               GAsyncReadyCallback callback,
                                               gpointer            user_data);
gboolean mm_sit_client_send_ussd_finish        (MMSitClient        *self,
                                               GAsyncResult       *res,
                                               GError            **error);

void     mm_sit_client_cancel_ussd             (MMSitClient        *self,
                                               GCancellable       *cancellable,
                                               GAsyncReadyCallback callback,
                                               gpointer            user_data);
gboolean mm_sit_client_cancel_ussd_finish      (MMSitClient        *self,
                                               GAsyncResult       *res,
                                               GError            **error);

G_DEFINE_AUTOPTR_CLEANUP_FUNC (MMSitClient, g_object_unref)

#endif /* MM_SIT_CLIENT_H */

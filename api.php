<?php
defined('BASEPATH') or exit('No direct script access allowed');

class Api extends CI_Controller
{
    function __construct()
    {
        parent::__construct();
    }

    public function index()
    {
        return $this->output
            ->set_content_type('application/json')
            ->set_output(json_encode(["status" => "error", "message" => "Not found parameter!"]));
    }

    public function simpan()
    {
        header('Content-Type: application/json');

        $apikey = $this->input->post('apikey');
        $rfid = $this->input->post('uid');

        if (!$apikey || !$rfid) {
            return $this->output->set_output(json_encode([
                "status" => "error",
                "message" => "Parameter tidak lengkap"
            ]));
        }

        $instansi = $this->db->from('instansi')->where('instansi_code', $apikey)->get()->row();
        if (!$instansi) {
            return $this->output->set_output(json_encode([
                "status" => "error",
                "message" => "Instansi tidak ditemukan"
            ]));
        }

        $date = date('Y-m-d');
        $time = date('H:i:s');
        $datetime = "$date $time";

        $role = null;
        $uid = null;
        $name = null;

        if ($instansi->instansi_mode == "cek") {
            // Cek siswa
            $siswa = $this->db->from('siswa')
                ->where('siswa_code_rfid', $rfid)
                ->where('instansi_id', $instansi->instansi_id)
                ->get()
                ->row();

            if ($siswa) {
                $role = 'siswa';
                $uid = $siswa->siswa_id;
                $name = $siswa->siswa_nama_lengkap;
            } else {
                // Cek guru
                $guru = $this->db->from('guru')
                    ->where('guru_code_rfid', $rfid)
                    ->where('instansi_id', $instansi->instansi_id)
                    ->get()
                    ->row();

                if ($guru) {
                    $role = 'guru';
                    $uid = $guru->guru_id;
                    $name = $guru->guru_nama_lengkap;
                } else {
                    return $this->output->set_output(json_encode([
                        "status" => "error",
                        "message" => "ID Unknown"
                    ]));
                }
            }

            return $this->output->set_output(json_encode([
                "status" => "success",
                "fullname" => $name,
                "message" => "Data " . $role . " ada"
            ]));
        } elseif ($instansi->instansi_mode == "add" || $instansi->instansi_mode == "set") {
            $sql = "INSERT INTO rfid_scans (uid, scanned_at) VALUES (?, NOW())";
            $this->db->query($sql, array($rfid));
            $response = array(
                "status" => "success",
                "fullname" => $rfid,
                "message" => "UID Tersimpan"
            );
            $this->output->set_header('Content-Type: application/json; charset=utf-8');
            echo json_encode($response);
            exit();
        } elseif ($instansi->instansi_mode == "reader") {


            // Cek siswa/guru sekaligus pakai UNION
            $siswaGuru = $this->db->query("
                SELECT 'siswa' AS role, siswa_id AS uid, siswa_nama_lengkap AS name
                FROM siswa
                WHERE siswa_code_rfid = ? AND instansi_id = ?
                UNION
                SELECT 'guru' AS role, guru_id AS uid, guru_nama_lengkap AS name
                FROM guru
                WHERE guru_code_rfid = ? AND instansi_id = ?
                LIMIT 1
            ", [$rfid, $instansi->instansi_id, $rfid, $instansi->instansi_id])->row();

            if (!$siswaGuru) {
                return $this->output->set_output(json_encode([
                    "status" => "error",
                    "message" => "ID Unknown"
                ]));
            }

            $role = $siswaGuru->role;
            $uid  = $siswaGuru->uid;
            $name = $siswaGuru->name;

            // Cek presensi hari ini
            $presensi = $this->db->get_where('presensi', [
                'uid'              => $uid,
                'instansi_id'      => $instansi->instansi_id,
                'presensi_tanggal' => $date,
                'presensi_role'    => $role
            ])->row();

            if ($presensi) {
                // Case: sudah ada presensi
                if (is_null($presensi->presensi_time_in) && is_null($presensi->presensi_time_out)) {
                    // Update time_in
                    $this->db->update('presensi', [
                        'from'               => 'kartu',
                        'presensi_jenis'     => 'hadir',
                        'presensi_time_in'   => $time,
                        'presensi_update_at' => $datetime
                    ], ['presensi_id' => $presensi->presensi_id]);

                    $this->insertPresensiNotif($presensi->presensi_id, $instansi->instansi_id, $uid, $role, $datetime);

                    return $this->output->set_output(json_encode([
                        "status"   => "success",
                        "fullname" => $name,
                        "message"  => "Anda Masuk"
                    ]));
                } elseif (is_null($presensi->presensi_time_out) && !is_null($presensi->presensi_time_in)) {
                    $timeIn = strtotime($presensi->presensi_time_in);
                    $diffMinutes = (time() - $timeIn) / 60;

                    if ($diffMinutes >= 60) {
                        // Update time_out
                        $this->db->update('presensi', [
                            'from'               => 'kartu',
                            'presensi_time_out'  => $time,
                            'presensi_update_at' => $datetime
                        ], ['presensi_id' => $presensi->presensi_id]);

                        $this->insertPresensiNotif($presensi->presensi_id, $instansi->instansi_id, $uid, $role, $datetime);

                        return $this->output->set_output(json_encode([
                            "status"   => "success",
                            "fullname" => $name,
                            "message"  => "Anda Pulang"
                        ]));
                    }

                    return $this->output->set_output(json_encode([
                        "status"   => "success",
                        "fullname" => $name,
                        "message"  => "Sudah Presensi"
                    ]));
                }

                return $this->output->set_output(json_encode([
                    "status"   => "success",
                    "fullname" => $name,
                    "message"  => "Presensi Lengkap"
                ]));
            }

            // Belum ada presensi → insert baru
            $data = [
                'from'               => 'kartu',
                'uid'                => $uid,
                'instansi_id'        => $instansi->instansi_id,
                'presensi_role'      => $role,
                'presensi_jenis'     => 'hadir',
                'presensi_tanggal'   => $date,
                'presensi_time_in'   => $time,
                'presensi_time_out'  => null,
                'presensi_create_at' => $datetime,
                'presensi_update_at' => $datetime
            ];
            $this->db->insert('presensi', $data);
            $presensi_id = $this->db->insert_id();

            $this->insertPresensiNotif($presensi_id, $instansi->instansi_id, $uid, $role, $datetime);

            return $this->output->set_output(json_encode([
                "status"   => "success",
                "fullname" => $name,
                "message"  => "Anda Masuk"
            ]));
        } else {
        }
    }


    private function insertPresensiNotif($presensi_id, $instansi_id, $uid, $role, $datetime)
    {
        // Cek apakah sudah ada notifikasi untuk presensi ini
        $exists = $this->db->from('presensi_notif')
            ->where([
                'uid' => $uid,
                'presensi_id' => $presensi_id,
                'instansi_id' => $instansi_id,
                'presensi_notif_role' => $role,
                'presensi_notif_jenis' => 'WhatsApp Gateway',
                'presensi_notif_status' => 0
            ])
            ->get()
            ->row();

        if (!$exists) {
            // Insert jika belum ada
            $this->db->insert('presensi_notif', [
                'presensi_notif_jenis' => 'WhatsApp Gateway',
                'presensi_notif_status' => 0,
                'presensi_notif_role' => $role,
                'presensi_notif_create_at' => $datetime,
                'presensi_notif_update_at' => $datetime,
                'presensi_id' => $presensi_id,
                'instansi_id' => $instansi_id,
                'uid' => $uid,
            ]);
        }
    }


    public function pengaturan($apikey)
    {
        header('Content-Type: application/json');

        $instansi = $this->db->from('instansi')
            ->where('instansi_code', $apikey)
            ->get()
            ->row();

        if (!$instansi) {
            echo json_encode([
                'status' => 'error',
                'message' => 'Instansi tidak ditemukan atau API key tidak valid.'
            ]);
            return;
        }

        $settings = [
            'status' => 'success',
            'mode' => $instansi->instansi_mode ?? 'reader',
            'tanggal' => date('Y-m-d'),
            'jam' => date('H:i:s'),
            'description' => 'Mode saat ini untuk perangkat.',
            'options' => [
                'alarm' => 1,
                'lcd' => 1,
                'capture' => 0
            ]
        ];

        echo json_encode($settings);
    }
}

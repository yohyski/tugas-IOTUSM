<?php
include "koneksi.php";

if(!isset($_POST['suhu'],$_POST['kelembapan'],$_POST['waktu'])){
  die("DATA TIDAK LENGKAP");
}

$s = $_POST['suhu'];
$h = $_POST['kelembapan'];
$w = $_POST['waktu'];

mysqli_query($conn,"
INSERT INTO data(suhu,kelembapan,waktu)
VALUES('$s','$h','$w')
");

echo "OK";
?>

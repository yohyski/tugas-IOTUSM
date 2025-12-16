<?php
include "koneksi.php";
$q = mysqli_query($conn,"SELECT * FROM data ORDER BY waktu DESC LIMIT 1");
echo json_encode(mysqli_fetch_assoc($q));
?>

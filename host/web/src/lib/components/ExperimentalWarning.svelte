<script lang="ts">
  import Icon from "./Icon.svelte";
</script>

<div class="note warn" data-testid="experimental-warning">
  <Icon name="alert" />
  <strong>ซอฟต์แวร์ทดลอง</strong>
  <span>
    tinkerglass ยังอยู่ในช่วงเริ่มต้น และ DJI ไม่ได้เป็นผู้ทำหรือดูแล ทดสอบกับ firmware 01.00.1600
    เท่านั้น การติดตั้งอาจมีผลที่ไม่คาดคิดกับแว่นของคุณ และคุณต้องรับความเสี่ยงเอง ถ้าล่มซ้ำ ๆ
    หรือเริ่มทำงานไม่ปกติ แว่นจะกลับไปเมนูเดิมของ DJI และไฟล์ระบบของ DJI ไม่ถูกแก้ไขเลย
  </span>
</div>

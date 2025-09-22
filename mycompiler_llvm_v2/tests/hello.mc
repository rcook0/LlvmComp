// simple function and main demo
fn add(a, b) { 
  return a + b; 
}

fn main() {
  let x = 1 + 2 * 3;
  print(x);
  let y = add(10, x);
  print(y);
  while (y > 0) { y = y - 3; }
  if (y == 0) { print(42); } else { print(99); }
  return 0;
}

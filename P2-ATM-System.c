// #3
#include <stdio.h>

static void clear_input_line(void) {
  int ch;
  while ((ch = getchar()) != '\n' && ch != EOF) {

  }
}

static int read_int(const char *prompt, int *value) {
  for (;;) {
  printf("%s", prompt);
  int result = scanf("%d", value);
  if (result == 1) {
  return 1;
  }
  if (result == EOF) {
  return 0;
  }
  printf("Invalid input. Please enter a number.\n");
  clear_input_line();
  }
}

static int read_float(const char *prompt, float *value) {
  for (;;) {
  printf("%s", prompt);
  int result = scanf("%f", value);
  if (result == 1) {
  return 1;
  }
  if (result == EOF) {
  return 0;
  }
  printf("Invalid amount. Please enter a number.\n");
  clear_input_line();
  }
}

static void check_balance(float balance) {
  printf("\nYour current balance is: ₹%.2f\n", balance);
}

static float deposit(float balance) {
  float amount = 0;

  if (!read_float("\nEnter the amount to deposit: ₹", &amount)) {
  return balance;
  }

  if (amount > 0) {
  balance += amount;
  printf("\n₹%.2f deposited successfully!\n", amount);
  } else {
  printf("\nInvalid amount. Deposit failed.\n");
  }

  return balance;
}

static float withdraw(float balance) {
  float amount = 0;

  if (!read_float("\nEnter the amount to withdraw: ₹", &amount)) {
  return balance;
  }

  if (amount > 0 && amount <= balance) {
  balance -= amount;
  printf("\n₹%.2f withdrawn successfully!\n", amount);
  } else if (amount > balance) {
  printf("\nInsufficient balance! Withdrawal failed.\n");
  } else {
  printf("\nInvalid amount. Withdrawal failed.\n");
  }

  return balance;
}

int main(void) {
  float balance = 1000.0f;
  int choice;

  for (;;) {
  printf("\n===== ATM SYSTEM =====\n");
  printf("1. Check Balance\n");
  printf("2. Deposit Money\n");
  printf("3. Withdraw Money\n");
  printf("4. Exit\n");

  if (!read_int("Enter your choice: ", &choice)) {
  printf("\nThank you for using the ATM. Goodbye!\n");
  return 0;
  }

  switch (choice) {
  case 1:
  check_balance(balance);
  break;
  case 2:
  balance = deposit(balance);
  break;
  case 3:
  balance = withdraw(balance);
  break;
  case 4:
  printf("Thank you for using the ATM. Goodbye!\n");
  return 0;
  default:
  printf("Invalid choice. Please try again.\n");
  }
  }
}

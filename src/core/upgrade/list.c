#include "list.h"

UpgradeDescription UPGRADES[] = {
    { .title = L"Parking attractiveness",
      .description = L"Buy ads to attract more new customers",
      .max_level = 8,
      .price = 10000.0,
      .modifiers = { .attractiveness = 0.05 } },
    { .title = L"Improve barrier efficiency",
      .description = L"Invest in better barrier equipment, to allow cars to enter and leave "
                     L"faster, reducing congestions, and improving satisfaction",
      .max_level = 10,
      .price = 50.0,
      .modifiers = { .frames_to_open_barrier = -3, .satisfaction_daily_change = 0.002 } },
    { .title = L"Optimize daily expenses",
      .description = L"Reduce daily expenses to save money, and improve profitability",
      .max_level = 5,
      .price = 1000.0,
      .modifiers = { .daily_expenses = -150.0 } },
    { .title = L"Clean the parking lot",
      .description = L"Clean the parking lot to get a small boost in customer satisfaction",
      .max_level = 20,
      .price = 150.0,
      .modifiers = { .satisfaction = 0.02 } },
    { .title = L"Price increases",
      .description = L"Increase the hourly rate of the parking, but in return will lose some "
                     L"clients and satisfaction",
      .max_level = 6,
      .price = 1000.0,
      .modifiers = { .hourly_rate = 0.4,
                     .satisfaction_daily_change = -0.002,
                     .attractiveness = -0.04 } },
    { .title = L"Employee satisfaction",
      .description = L"Improve working conditions to improve service quality and customer "
                     L"satisfaction. Adds additional daily expenses",
      .max_level = 7,
      .price = 750.0,
      .modifiers = { .satisfaction_daily_change = 0.004, .daily_expenses = 250.0 } },
    { .title = L"Prestige boost",
      .description = L"Improve the parking's prestige to attract better clients",
      .max_level = 5,
      .price = 500.0,
      .modifiers = { .prestige = 0.05 } },
    { .title = L"Sabotage the competition",
      .description = L"Steal clients from your competitors by writing bad reviews on their parking",
      .max_level = 5,
      .price = 1500.0,
      .modifiers = { .attractiveness = 0.15 } }
};

const uint8_t UPGRADE_COUNT = sizeof(UPGRADES) / sizeof(UpgradeDescription);

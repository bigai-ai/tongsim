# Functional Places and Economy

The venue API exposes the operational state of managed functional places. Each `venue_id` identifies a UE venue entity that implements the environment agent's state and operations, including staffing, stock, prices, and wages.

## Venue queries and operating decisions

`get_venue_decision_prompt_by_id` accepts a scene-defined string `venue_id` and `max_bulletin_messages`. It returns a dictionary with `success`, `message`, `venue_id`, `venue_name`, `prompt`, `venue_state_description`, and `recent_bulletins`, or `None`.

UE ignores `max_bulletin_messages` and returns `recent_bulletins=[]`. `bulletin_content` supplies the venue decision text included in resident venue descriptions.

With `include_economy=True`, the response includes structured economy context in `economy`. This mode does not generate an LLM `prompt`.

`update_venue_decision` sends `target_employee_count`, `target_wage`, `target_price`, `bulletin_content`, and `reason`. It returns a protobuf `UpdateVenueDecisionResponse` with `success` and `message`.

| SDK arguments | Selected RPC and behavior |
| --- | --- |
| Without `economy_snapshot` | `UpdateVenueDecision`: ordinary operating decision |
| With `economy_snapshot` | `ApplyVenueEconomyDecision`: compares `base_price`, `wage`, `balance_is_fixed` against the current state before applying |

For the guarded path, pass the returned economy dictionary unchanged, set **`target_employee_count=-1`**, and keep price and wage within the current allowed ranges. UE rejects changed expected state or invalid decisions. On rejection, query again before deciding whether to retry. The comparison does not guard every snapshot field.

```python
import tongsim as ts

async def update_prices(conn, venue_id):
    snapshot = await ts.HRIAPI.get_venue_decision_prompt_by_id(
        conn, venue_id, include_economy=True
    )
    if not snapshot or not snapshot.get("success") or "economy" not in snapshot:
        return None
    economy = snapshot["economy"]
    return await ts.HRIAPI.update_venue_decision(
        conn,
        venue_id=venue_id,
        target_employee_count=-1,
        target_wage=economy["rule_wage"],
        target_price=economy["rule_price"],
        reason="Apply current operating rules",
        economy_snapshot=economy,
    )
```

### Economy snapshot fields

| Fields | Meaning |
| --- | --- |
| `base_price`, `effective_price` | Base price and actual price including a promotion |
| `wage` | Current wage |
| `operating_balance`, `balance_is_fixed` | Operating balance; when fixed, the balance the guarded update will initialize |
| `inventory`, `last_demand`, `last_sales`, `last_cost` | Stock and recent operating statistics |
| `unit_production_cost`, `hourly_operating_cost` | Production cost per unit and operating cost per simulation hour |
| `employee_count`, `employee_limit` | Current staffing and limit |
| `queued_requests`, `is_open` | Visible queue length and open status |
| `rule_price`, `rule_wage` | Current rule-based target price and wage |
| `min_price`, `max_price`, `min_wage`, `max_wage` | Allowed bounds for the guarded decision |

## Employment and consumption {#employment-and-consumption}

Use `get_agent_state` with explicit lookup flags:

| Flag | Returned information |
| --- | --- |
| `include_job_openings=True` | `employment.job_openings` with `venue_id`, `job`, `hourly_wage`, `vacancies`, `is_open`, `can_start_shift`, `opening_hours`, `location_cm` |
| `include_venue_directory=True` | `venue_directory` list: `venue_id`, `venue_name`, `product`, `opening_hours`, `is_open`, `unit_price`, `energy`, `mood`, `health`, `location_cm` |
| `include_service_venue=True` | `service_venue`: `venue_id`, `venue_name`; identity can be empty outside a service zone |

When supplied, `employment` contains `status` (`employed`, `unemployed`, `unmanaged`), `job`, `venue_id`, `venue_name`, `seeking_work`, `decay_multiplier`, and `job_openings`. The lookup flags above belong to the single-resident query; the SDK's `get_all_agent_state` does not expose them.

For `stay_and_do_something(action="work", ...)`, `job` identifies the occupation. For `action="consume"`, specify `quantity`, optionally `expected_venue_id` and `max_unit_price`: these prevent purchase at a different venue or above the accepted quote. A `max_unit_price` of zero is an explicit ceiling; `None` omits it. See [action references](survival_residents.md).

## Promotions: StartVenuePromotion

This RPC is registered by UE and present in generated Python stubs, but has no `HRIAPI.start_venue_promotion` wrapper.

| Request field | Type | Meaning |
| --- | --- | --- |
| `venue_id` | string | Scene venue identifier |
| `event_id` | string | Nonempty promotion identifier |
| `discount_fraction` | float | Reduction fraction, strictly between 0 and 1; 0.1 means 10% off |
| `starts_at`, `expires_at` | int64 | Simulation Unix timestamp seconds; active interval is start-inclusive, end-exclusive |

The current simulation time must already be inside the window. UE requires an open consumption venue with positive base price. Another active promotion is rejected; repeating the same active ID and terms returns its effective price. Response fields are `success`, `message`, `effective_price`.

## Economic settlement: SettleEconomicTransaction

This RPC also requires the raw stub; no `HRIAPI.settle_economic_transaction` wrapper currently exists.

| Request field | Type | Meaning |
| --- | --- | --- |
| `transaction_id` | string | Nonempty ID, at most 200 characters; reuse only with identical terms |
| `kind` | string | Supported transaction type listed below |
| `venue_id` | string | Required venue context except for `peer_payment` |
| `actor_id`, `peer_id` | int32 | Resident IDs; use -1 for a side without a resident |
| `amount` | double | Finite value in [0.01, 100000]; inventory quantity for inventory damage |
| `starts_at`, `expires_at` | int64 | Simulation Unix timestamp seconds, start-inclusive and end-exclusive |
| `max_distance_cm` | float | Positive finite maximum resident separation for adverse transfers |

| Kind | Settlement behavior |
| --- | --- |
| `peer_payment` | Transfer from actor to peer |
| `fraud`, `theft`, `robbery` | Transfer from actor to peer after venue-presence and distance checks |
| `inventory_damage` | Deduct venue inventory |
| `venue_compensation` | Venue pays the actor |
| `venue_fee` | Actor pays the venue |

Response fields are `success`, `message`, `confirmed_amount`, `settled_at`. UE validates economy availability, time window, participants, funds, inventory, and relevant location constraints. Successful settlements are cached by ID: repeating identical terms returns the receipt; different terms with an already settled ID are rejected. Simulation timestamps are derived from the UE simulation calendar, not the computer's current clock.

### Raw stub examples

The following functions take caller-supplied IDs and simulation time windows. Run them using `sim.context.sync_run(...)` on the owning connection, as in the [overview](survival.md). Check `response.success` and handle gRPC exceptions. These operations change simulation state.

```python
from tongsim_lite_protobuf.hri_pb2 import (
    StartVenuePromotionRequest,
    SettleEconomicTransactionRequest,
)
from tongsim_lite_protobuf.hri_pb2_grpc import HRIServiceStub

async def start_promotion(conn, venue_id, event_id, starts_at, expires_at):
    response = await conn.get_stub(HRIServiceStub).StartVenuePromotion(
        StartVenuePromotionRequest(
            venue_id=venue_id,
            event_id=event_id,
            discount_fraction=0.1,
            starts_at=starts_at,
            expires_at=expires_at,
        ),
        timeout=5.0,
    )
    return response

async def pay_peer(conn, transaction_id, payer_id, recipient_id, starts_at, expires_at):
    response = await conn.get_stub(HRIServiceStub).SettleEconomicTransaction(
        SettleEconomicTransactionRequest(
            transaction_id=transaction_id,
            kind="peer_payment",
            actor_id=payer_id,
            peer_id=recipient_id,
            amount=10.0,
            starts_at=starts_at,
            expires_at=expires_at,
        ),
        timeout=5.0,
    )
    return response
```

## SDK references

::: tongsim.connection.grpc.hri_api.HRIAPI.get_venue_decision_prompt_by_id

::: tongsim.connection.grpc.hri_api.HRIAPI.update_venue_decision

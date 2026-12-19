[ComponentEditorProps(category: "GameScripted/Misc", description: "BFA procedural mech leg IK component")]
class BFA_MechLegComponentClass : ScriptComponentClass
{
}

class BFA_MechLegComponent : ScriptComponent
{
	[Attribute("1", UIWidgets.EditBox, "Height added to the middle of a swing")]
	float m_fStepHeight;

	[Attribute("false", UIWidgets.CheckBox, "Fold the rear knee early and sweep the foot low under the moving hip.", category: "Leg Rig")]
	bool m_bReverseKneeSweep;

	[Attribute("3", UIWidgets.EditBox, "Total height the leg can trace for obstacles")]
	float m_fObstacleStepHeight;

	[Attribute("0.4", UIWidgets.Slider, "Fraction of gait cycle spent in swing", "0.2 0.49 0.01")]
	float m_fSwingFraction;

	[Attribute("0.3", UIWidgets.EditBox, "Ignore measured root motion below this speed")]
	float m_fMotionDeadZone;

	[Attribute("0.2", UIWidgets.EditBox, "Proxy root-motion smoothing window in seconds")]
	float m_fProxySmoothTime;

	[Attribute("3.0", UIWidgets.EditBox, "Stride length at reference speed")]
	float m_fStrideLength;

	[Attribute("5.0", UIWidgets.EditBox, "Reference speed for stride growth")]
	float m_fStrideRefSpeed;

	[Attribute("0.25", UIWidgets.EditBox, "Stride growth exponent")]
	float m_fStrideGrowth;

	[Attribute("1.5", UIWidgets.EditBox, "Minimum stride length")]
	float m_fStrideMin;

	[Attribute("4.0", UIWidgets.EditBox, "Maximum stride length")]
	float m_fStrideMax;

	[Attribute("0.35", UIWidgets.EditBox, "Minimum gait cycles per second")]
	float m_fMinCadence;

	[Attribute("1.8", UIWidgets.EditBox, "Maximum gait cycles per second")]
	float m_fMaxCadence;

	[Attribute("3.0", UIWidgets.EditBox, "Maximum forward/back prediction for a foot target")]
	float m_fMaxFootLead;

	[Attribute("0.8", UIWidgets.EditBox, "Most a foot steps SIDEWAYS ahead of its rest spot when strafing, in metres (scaled by Size Scale). Lower = no wide side steps.")]
	protected float m_fMaxSideLead;

	[Attribute("0.35", UIWidgets.Slider, "Feet never cross: a foot stays at least this share of its rest distance on its own side of the body (0 = may reach the centre line).", "0 1 0.05")]
	protected float m_fNoCrossMargin;

	[Attribute("12.0", UIWidgets.EditBox, "Clamp measured root speed used by the visual rig")]
	float m_fMaxMeasuredSpeed;

	[Attribute(desc: "Optional: foot or ankle joint marker (usually J3), used by the IK debug view and optionally as the foot rest position.")]
	ref PointInfo m_LastBone;

	[Attribute("false", UIWidgets.CheckBox, "Use the J3 Last Bone marker's INITIAL model-space location as the idle foot position, rather than this leg entity's origin. Safe for rigs whose foot is offset from the leg origin.", category: "Leg Rig")]
	bool m_bFootRestAtLastBone;

	// ---- Your own leg model / rig ---------------------------------------------------------------
	[Attribute("1", UIWidgets.Auto, "SIZE SCALE of this leg. 1 = Sentinel leg. Scales step height, stride, foot lead and ground search so giant legs walk with giant steps. Use the same value as the mech's Movement > Size Scale.", category: "Leg Rig")]
	float m_fSizeScale;

	[Attribute("0 0 0", UIWidgets.Auto, "Where this foot rests, from the leg's attach point, in the MECH's directions: X = sideways OUT from the body, Y = up, Z = forward. Mirrored automatically for left legs. Spiders / quads: e.g. 1.5 0 0.5 puts the foot out to the side and a bit forward. 0 0 0 = straight below the hip (human-style).", category: "Leg Rig")]
	vector m_vFootRestOffset;

	[Attribute("TargetX", UIWidgets.EditBox, "Anim graph float variable for the IK target X (leg model space). Change only if your own graph uses other names.", category: "Leg Rig")]
	string m_sTargetVarX;

	[Attribute("TargetY", UIWidgets.EditBox, "Anim graph float variable for the IK target Y.", category: "Leg Rig")]
	string m_sTargetVarY;

	[Attribute("TargetZ", UIWidgets.EditBox, "Anim graph float variable for the IK target Z.", category: "Leg Rig")]
	string m_sTargetVarZ;

	[Attribute("SOUND_MECH_STEP", UIWidgets.EditBox, "Footstep sound event (needs SCR_SoundDataComponent on the leg). Empty = silent.", category: "Leg Rig")]
	string m_sStepSoundEvent;

	[Attribute("SOUND_MECH_SERVO", UIWidgets.EditBox, "Servo sound event played when the foot lifts for a step (same .acp as the footstep). Empty = silent.", category: "Leg Rig")]
	string m_sServoSoundEvent;

	[Attribute("0.1", UIWidgets.Auto, "Camera shake per footstep (0 = none). Small walkers / spiders: 0.", category: "Leg Rig")]
	float m_fStepCameraShake;

	[Attribute("1", UIWidgets.Slider, "LIMP: how much this leg limps when damaged (shorter, lower, dragging steps). 0 = never limps. Needs a LEG hit zone on the leg (Mech_Leg_Base.et has one).", "0 2 0.1", category: "Leg Rig")]
	protected float m_fLimpStrength;

	[Attribute("0.0", UIWidgets.EditBox, "Optional visual sole trim in metres. Leave at 0 unless a specific leg model has a known IK-marker-to-sole offset.")]
	float m_fFootSoleDrop;

	protected AnimationControllerComponent m_AnimController;
	protected vector m_vIKTargetVars;
	protected BFA_MechLegPair m_Pair;

	// Cosmetic only. A shared last index prevents consecutive left/right repeats.
	protected static int s_iLastDry = -1;
	protected static int s_iLastWet = -1;
	protected static int s_iLastServo = -1;
	protected int NextContactTake(int count, int last)
	{
		if (last < 0)
			return Math.RandomInt(0, count);
		return (last + Math.RandomInt(1, count)) % count;
	}

	protected void PlayLegContact(string eventName, bool lift)
	{
		IEntity legOwner = GetOwner();
		if (!legOwner || eventName.IsEmpty() || System.IsConsoleApp())
			return;
		SCR_SoundDataComponent data = SCR_SoundDataComponent.Cast(legOwner.FindComponent(SCR_SoundDataComponent));
		string take = eventName;
		if (data && lift && eventName == "SOUND_MECH_SERVO")
		{
			s_iLastServo = NextContactTake(4, s_iLastServo);
			take = string.Format("SOUND_MECH_SERVO_%1", s_iLastServo);
		}
		else if (data && !lift && eventName == "SOUND_MECH_STEP")
		{
			vector surface, extent;
			vector waterMatrix[4];
			EWaterSurfaceType waterType;
			bool wet = ChimeraWorldUtils.TryGetWaterSurface(legOwner.GetWorld(), m_vPlantedFoot, surface, waterType, waterMatrix, extent);
			if (wet && surface[1] > m_vPlantedFoot[1] + 0.025)
			{
				s_iLastWet = NextContactTake(4, s_iLastWet);
				take = string.Format("SOUND_MECH_WET_%1", s_iLastWet);
			}
			else
			{
				s_iLastDry = NextContactTake(7, s_iLastDry);
				take = string.Format("SOUND_MECH_STEP_%1", s_iLastDry);
			}
		}
		if (take == eventName || !data.GetAudioSourceConfiguration(take))
		{
			SCR_SoundManagerModule.CreateAndPlayAudioSource(legOwner, eventName);
			return;
		}

		// The planted foot is a world-space contact. Do not attach its tail to the moving hip.
		vector contactTransform[4];
		legOwner.GetWorldTransform(contactTransform);
		if (!lift)
			contactTransform[3] = m_vPlantedFoot;
		AudioSystem.PlayEvent("{8B7D7D9A72F30BAD}Sounds/SampleMech.acp", take, contactTransform);
	}
	protected IEntity m_BodyEntity;
	protected bool m_bIsLeftLeg;
	protected bool m_bLegInitialized;

	// Freeze the J3 model-local REST position before animation is driven, so the
	// target never follows its own moving IK bone (feedback-loop avoidance).
	protected bool m_bFootRestCaptured;
	protected vector m_vFootRestModel;

	// World-space foot state. During stance m_vPlantedFoot never moves with the mech root.
	protected vector m_vPlantedFoot;
	protected vector m_vSwingFrom;
	protected vector m_vSwingTarget;
	protected vector m_vCurrentIK;
	protected bool m_bWasSwinging;

	// V15: the mech root is the single clock for procedural gait.
	// Child legs no longer run their own EOnFrame/fallback loop.
	protected int m_iRootDrivenTicks;

	// Limp: 0 healthy .. 1 destroyed (times Limp Strength). Re-read twice a second.
	protected float m_fLimp;
	protected int m_iNextLimpCheckMs;


	//------------------------------------------------------------------------------------------------
	//! 0 = healthy, 1 = destroyed leg (more with Limp Strength above 1).
	float GetLimp()
	{
		return m_fLimp;
	}

	//------------------------------------------------------------------------------------------------
	float GetSwingFraction()
	{
		return Math.Clamp(m_fSwingFraction, 0.2, 0.49);
	}

	//------------------------------------------------------------------------------------------------
	protected void UpdateLimp()
	{
		BaseWorld world = GetOwner().GetWorld();
		if (!world)
			return;
		int now = world.GetWorldTime();
		if (now < m_iNextLimpCheckMs && m_iNextLimpCheckMs - now < 1000)
			return;
		m_iNextLimpCheckMs = now + 500;

		m_fLimp = 0;
		if (m_fLimpStrength <= 0)
			return;

		if (m_BodyEntity)
		{
			BFA_MechMovementComponent movement = BFA_MechMovementComponent.Cast(m_BodyEntity.FindComponent(BFA_MechMovementComponent));
			if (movement && !movement.LegDamageSlows())
				return; // boss
		}

		BFA_MechPartHitZone zone = BFA_MechPartHitZone.FindOn(GetOwner());
		if (!zone || zone.GetPartType() != BFA_EMechPart.LEG)
			return;

		float limp = 0;
		if (zone.IsDisabled())
			limp = 1.0;
		else if (zone.GetMaxHealth() > 0)
			limp = Math.Clamp(1.0 - zone.GetHealth() / zone.GetMaxHealth(), 0, 1) * 0.6; // hurt: a lighter limp
		m_fLimp = limp * m_fLimpStrength;
	}

	//------------------------------------------------------------------------------------------------
	float GetHeight()
	{
		return m_vPlantedFoot[1];
	}

	//------------------------------------------------------------------------------------------------
	float GetMotionDeadZone()
	{
		return m_fMotionDeadZone;
	}

	//------------------------------------------------------------------------------------------------
	float GetProxySmoothTime()
	{
		return m_fProxySmoothTime;
	}

	//------------------------------------------------------------------------------------------------
	float GetMinCadence()
	{
		return m_fMinCadence;
	}

	//------------------------------------------------------------------------------------------------
	float GetMaxCadence()
	{
		return m_fMaxCadence;
	}

	//------------------------------------------------------------------------------------------------
	float GetMaxMeasuredSpeed()
	{
		return m_fMaxMeasuredSpeed;
	}

	//------------------------------------------------------------------------------------------------
	float StrideAt(float speed)
	{
		float refSpeed = Math.Max(m_fStrideRefSpeed, 0.01);
		float baseSpeed = Math.Max(speed, 0.01);
		float stride = m_fStrideLength * Math.Pow(baseSpeed / refSpeed, m_fStrideGrowth);
		return Math.Clamp(stride, m_fStrideMin, m_fStrideMax);
	}

	//------------------------------------------------------------------------------------------------
	vector TraceGroundFromPos(vector pos)
	{
		BaseWorld world = GetOwner().GetWorld();
		if (!world)
			return pos;

		vector localUp = vector.Up;
		if (m_BodyEntity)
		{
			localUp = m_BodyEntity.GetTransformAxis(1);
			if (localUp.LengthSq() > 0.0001)
				localUp.Normalize();
			else
				localUp = vector.Up;
		}

		// Search far enough down for tall legs: the hip of a giant can be 10+ m above the ground.
		vector from = pos + localUp * m_fObstacleStepHeight;
		vector to = pos - localUp * Math.Max(m_fObstacleStepHeight * 2.0, 60.0);

		for (int i = 0; i < 4; i++)
		{
			TraceParam param = new TraceParam();
			param.Start = from;
			param.End = to;
			param.Flags = TraceFlags.WORLD | TraceFlags.ENTS;
			param.LayerMask = EPhysicsLayerPresets.Projectile;

			array<IEntity> excludeArray = { GetOwner() };
			if (m_BodyEntity)
				excludeArray.Insert(m_BodyEntity);
			param.ExcludeArray = excludeArray;

			float traceDistance = world.TraceMove(param, null);
			if (traceDistance >= 1.0)
				break;

			vector hitPosition = param.Start + (param.End - param.Start) * traceDistance;

			// Skip another part of our own walker and continue just below it.
			if (param.TraceEnt && m_BodyEntity && param.TraceEnt.GetRootParent() == m_BodyEntity)
			{
				from = hitPosition - localUp * 0.05;
				continue;
			}

			if (DiagMenu.GetBool(SCR_DebugMenuID.DEBUGUI_BFA_MECHCORE_DEBUG_IKTARGET))
				Shape.CreateArrow(param.Start, hitPosition, 0.1, Color.DODGER_BLUE, ShapeFlags.ONCE);

			return hitPosition;
		}

		return Vector(pos[0], SCR_TerrainHelper.GetTerrainY(pos), pos[2]);
	}

	//------------------------------------------------------------------------------------------------
	void ApplyIKToAnimation()
	{
		if (!m_AnimController)
			return;

		// A planted foot stays in world space while the hips turn. Limit the
		// animation target in the rotating hip frame, including during stance.
		if (m_Pair && m_Pair.UsesHipGait() && m_BodyEntity)
		{
			vector home = GetFootHome();
			vector delta = m_Pair.RotateHipFrame(m_BodyEntity.VectorToLocal(m_vCurrentIK - home), true);
			float reach = Math.Max(0.1, Math.Min(m_fMaxFootLead, m_fStrideMax * 0.40));
			float side = Math.Max(0.1, m_fMaxSideLead);
			float normSq = delta[0] * delta[0] / (side * side) + delta[2] * delta[2] / (reach * reach);
			if (normSq > 1.0)
			{
				float ratio = 1.0 / Math.Sqrt(normSq);
				delta[0] = delta[0] * ratio;
				delta[2] = delta[2] * ratio;
				m_vCurrentIK = home + m_BodyEntity.VectorToParent(m_Pair.RotateHipFrame(delta));
			}
		}

		vector localIKTargetPos = GetOwner().CoordToLocal(m_vCurrentIK);

		// Optional per-leg visual sole trim. V30 calibrates the Sentinel stance at the body-height
		// controller instead; this remains available only for models whose IK marker is
		// intentionally offset from the visible sole.
		localIKTargetPos[1] = localIKTargetPos[1] - Math.Max(m_fFootSoleDrop, 0.0);

		// This graph translates the bind-pose ankle. Its rear offset and
		// a long trailing step can put the target across the thigh axis,
		// reversing the solver's bend. Bias the sweep forward and round
		// off the rear limit in leg space before the chain can invert.
		if (m_bReverseKneeSweep && m_Pair && m_Pair.UsesHipGait())
		{
			float sweepZ = localIKTargetPos[2] + 0.334;
			// In straight travel the stance moves back one stride per cycle.
			// Add the returning foot's progress only during swing. This keeps
			// the two halves continuous even if the first swing tick is late.
			float blend = Math.Clamp((Math.AbsFloat(m_fSweepStride) - 0.1) / 0.8, 0.0, 1.0);
			blend *= 1.0 - Math.Clamp(Math.AbsFloat(m_Pair.GetYawRate()) / 0.45, 0.0, 1.0);
			if (blend > 0.0)
			{
				float phase = m_Pair.GetLegPhase(m_bIsLeftLeg);
				float swing = GetSwingFraction();
				float progress = SweepProgress(Math.Clamp(phase / swing, 0.0, 1.0));
				float offset = (progress - phase - 0.5 * (1.0 - swing)) * m_fSweepStride;
				sweepZ += (offset + 0.42 - sweepZ) * blend;
			}
			float excess = Math.Max(0.0, -0.22 - sweepZ);
			localIKTargetPos[2] = sweepZ + excess * excess / (0.14 + excess);
		}

		m_AnimController.SetFloatVariable(m_vIKTargetVars[0], localIKTargetPos[0]);
		m_AnimController.SetFloatVariable(m_vIKTargetVars[1], localIKTargetPos[1]);
		m_AnimController.SetFloatVariable(m_vIKTargetVars[2], localIKTargetPos[2]);
	}

	//------------------------------------------------------------------------------------------------
	//! Scales every distance tuned for a Sentinel-sized leg (once).
	protected bool m_bSizeScaled;
	protected void ApplySizeScale()
	{
		if (m_bSizeScaled)
			return;
		m_bSizeScaled = true;

		float k = m_fSizeScale;
		if (k <= 0 || Math.AbsFloat(k - 1.0) < 0.001)
			return;

		m_fStepHeight *= k;
		m_fObstacleStepHeight *= k;
		m_fStrideLength *= k;
		m_fStrideRefSpeed *= k;
		m_fStrideMin *= k;
		m_fStrideMax *= k;
		m_fMaxFootLead *= k;
		m_fMaxSideLead *= k;
		m_fMotionDeadZone *= k;
		m_fMaxMeasuredSpeed *= k;
	}

	//------------------------------------------------------------------------------------------------
	//! Where this foot stands when idle: use the initial J3 rest marker if enabled;
	//! otherwise retain the legacy leg-entity origin for existing mechs.
	//! Foot rest offsets follow the rotating lower body on hip-drive walkers.
	protected vector GetFootHome()
	{
		vector home = GetOwner().GetOrigin();
		if (m_bFootRestAtLastBone && m_bFootRestCaptured)
			home = GetOwner().CoordToParent(m_vFootRestModel);
		if (m_vFootRestOffset.LengthSq() < 0.000001)
			return home;

		IEntity body = m_BodyEntity;
		if (!body)
			body = GetOwner().GetRootParent();

		if (m_Pair && m_Pair.UsesHipGait())
			body = GetOwner();
		vector right = body.GetTransformAxis(0);
		vector up = body.GetTransformAxis(1);
		vector forward = body.GetTransformAxis(2);

		float side = 1.0;
		if (m_bIsLeftLeg)
			side = -1.0;

		return home + right * (m_vFootRestOffset[0] * side) + up * m_vFootRestOffset[1] + forward * m_vFootRestOffset[2];
	}

	//------------------------------------------------------------------------------------------------
	// Aim for the same hip lane at mid-stance. Integrating the turn arc
	// lets the inside foot take a short step without kicking sideways.
	protected vector PredictSweepPlant(vector home, float cadence, float swing)
	{
		float phase = Math.Min(m_Pair.GetLegPhase(m_bIsLeftLeg), swing);
		float t = Math.Min((0.5 + 0.5 * swing - phase) / cadence, 1.25);
		float yaw = m_Pair.GetYawRate();
		float angle = yaw * t;
		float sn = Math.Sin(angle);
		float cs = Math.Cos(angle);
		vector forward = m_BodyEntity.VectorToParent(m_Pair.RotateHipFrame("0 0 1"));
		forward[1] = 0;
		forward.Normalize();
		vector right = Vector(forward[2], 0, -forward[0]);
		vector arm = home - m_BodyEntity.GetOrigin();
		float x = vector.Dot(arm, right);
		float z = vector.Dot(arm, forward);
		float dist = m_Pair.GetSignedForwardSpeed() * t;
		float dx = x * (cs - 1.0) + z * sn;
		float dz = z * (cs - 1.0) - x * sn;
		if (Math.AbsFloat(angle) > 0.001)
		{
			dx += dist * (1.0 - cs) / angle;
			dz += dist * sn / angle;
		}
		else
			dz += dist;

		float bias = 0.09;
		vector goal = home + right * (dx + bias * sn) + forward * (dz + bias * cs);
		return TraceGroundFromPos(goal);
	}

	protected vector BuildSwingTarget()
	{
		vector neutral = GetFootHome();
		if (!m_Pair)
			return TraceGroundFromPos(neutral);

		float cadence = Math.Max(m_Pair.GetCadence(), 0.01);
		float swingFraction = Math.Clamp(m_fSwingFraction, 0.2, 0.49);

		// Raibert-style lookahead: remaining swing plus half the stance.
		float swingTime = swingFraction / cadence;
		float stanceTime = (1.0 - swingFraction) / cadence;
		float tau = Math.Clamp(swingTime + stanceTime * 0.5, 0.05, 1.5);

		if (m_bReverseKneeSweep && m_Pair.UsesHipGait() && m_BodyEntity)
			return PredictSweepPlant(neutral, cadence, swingFraction);
		vector lead = m_Pair.GetMeasuredVelocity() * tau;
		lead[1] = 0;

		// Limp: a hurt leg reaches less far.
		lead = lead * Math.Clamp(1.0 - 0.55 * m_fLimp, 0.2, 1.0);

		IEntity body = m_BodyEntity;
		if (!body)
			body = GetOwner().GetRootParent();

		// Turning: the rest spot swings round the body, so aim where it will be.
		vector target = neutral;
		float turn = m_Pair.GetYawRate() * tau;
		if (body && Math.AbsFloat(turn) > 0.001)
		{
			vector centre = body.GetOrigin();
			vector arm = neutral - centre;
			float c = Math.Cos(-turn);
			float sn = Math.Sin(-turn);
			// Rotate around world up (yaw + = right = clockwise seen from above).
			vector rotated = Vector(arm[0] * c - arm[2] * sn, arm[1], arm[0] * sn + arm[2] * c);
			target = centre + rotated;
		}

		if (!body)
		{
			float leadLen = lead.Length();
			float maxLead = Math.Max(m_fMaxFootLead, 0.1);
			if (leadLen > maxLead)
				lead = lead * (maxLead / leadLen);
			return TraceGroundFromPos(target + lead);
		}

		// Lead in the body's own directions: forward/back up to Max Foot Lead, sideways much less.
		vector leadLocal = m_Pair.RotateHipFrame(body.VectorToLocal(lead), true);
		leadLocal[0] = Math.Clamp(leadLocal[0], -Math.Max(m_fMaxSideLead, 0.0), Math.Max(m_fMaxSideLead, 0.0));
		leadLocal[2] = Math.Clamp(leadLocal[2], -Math.Max(m_fMaxFootLead, 0.1), Math.Max(m_fMaxFootLead, 0.1));
		leadLocal[1] = 0;

		// Never cross over to the other leg's side.
		vector targetLocal = m_Pair.RotateHipFrame(body.CoordToLocal(target), true) + leadLocal;
		vector restLocal = m_Pair.RotateHipFrame(body.CoordToLocal(neutral), true);
		float restSide = restLocal[0];
		float minSide = Math.AbsFloat(restSide) * Math.Clamp(m_fNoCrossMargin, 0, 1);
		if (restSide >= 0)
			targetLocal[0] = Math.Max(targetLocal[0], minSide);
		else
			targetLocal[0] = Math.Min(targetLocal[0], -minSide);

		return TraceGroundFromPos(body.CoordToParent(m_Pair.RotateHipFrame(targetLocal)));
	}

	//------------------------------------------------------------------------------------------------
	protected void BeginSwing()
	{
		m_vSwingFrom = m_vPlantedFoot;
		m_vSwingTarget = BuildSwingTarget();
		m_vCurrentIK = m_vSwingFrom;

		if (!m_sServoSoundEvent.IsEmpty())
			PlayLegContact(m_sServoSoundEvent, true);
	}

	//------------------------------------------------------------------------------------------------
	protected float SweepProgress(float s)
	{
		float ramp = 0.17;
		float eased;
		float rest = 1.0 - s;
		if (s < ramp)
			eased = s * s / (2.0 * ramp);
		else if (rest < ramp)
			eased = 1.0 - ramp - rest * rest / (2.0 * ramp);
		else
			eased = s - 0.5 * ramp;
		eased = eased / (1.0 - ramp);
		return eased;
	}


	protected float m_fSweepStride;

	protected void UpdateSwing(float legPhase)
	{
		float swingFraction = Math.Clamp(m_fSwingFraction, 0.2, 0.49);
		float s = Math.Clamp(legPhase / swingFraction, 0.0, 1.0);
		float eased = s * s * (3.0 - 2.0 * s);
		// Limp: a hurt leg barely lifts its foot (drags).
		float liftPhase = s;
		if (m_Pair.UsesHipGait())
			liftPhase = eased;
		float arc = 4.0 * liftPhase * (1.0 - liftPhase) * m_fStepHeight * Math.Clamp(1.0 - 0.65 * m_fLimp, 0.15, 1.0);

		if (m_bReverseKneeSweep && m_Pair.UsesHipGait())
		{
			// Short acceleration ramps leave a constant-speed carry between
			// them. Both endpoints have zero ground-relative velocity.
			eased = SweepProgress(s);
			// Re-evaluate only the airborne foot as steering changes.
			if (m_BodyEntity)
				m_vSwingTarget = PredictSweepPlant(GetFootHome(), Math.Max(m_Pair.GetCadence(), 0.01), swingFraction);

			// Retract vertically before passing the hip. Keep the sole
			// clear through mid-swing, then extend down into the plant.
			float fold = Math.Clamp(Math.Min(s / 0.34, (1.0 - s) / 0.46), 0.0, 1.0);
			arc = fold * fold * (3.0 - 2.0 * fold) * m_fStepHeight * Math.Clamp(1.0 - 0.65 * m_fLimp, 0.15, 1.0);
		}

		m_vCurrentIK = vector.Lerp(m_vSwingFrom, m_vSwingTarget, eased);
		m_vCurrentIK[1] = m_vCurrentIK[1] + arc;

		// Never let the visual foot arc go below the terrain under the current interpolation point.
		vector ground = TraceGroundFromPos(m_vCurrentIK);
		if (m_vCurrentIK[1] < ground[1])
			m_vCurrentIK[1] = ground[1];
	}

	//------------------------------------------------------------------------------------------------
	protected void FinishSwing()
	{
		m_vPlantedFoot = m_vSwingTarget;
		m_vCurrentIK = m_vPlantedFoot;

		if (!m_sStepSoundEvent.IsEmpty())
			PlayLegContact(m_sStepSoundEvent, false);

		if (m_fStepCameraShake > 0)
			SCR_CameraShakeManagerComponent.AddCameraShake(m_fStepCameraShake, 0);
	}

	//------------------------------------------------------------------------------------------------
	protected void Tick(IEntity owner, float timeSlice)
	{
		if (!m_bLegInitialized || !owner || !m_Pair || timeSlice <= 0)
			return;

		UpdateLimp();
		m_Pair.UpdateObservedMotion(timeSlice);

		float legPhase = m_Pair.GetLegPhase(m_bIsLeftLeg);
		bool moving = m_Pair.GetMeasuredSpeed() > 0;
		bool swinging = moving && legPhase < Math.Clamp(m_fSwingFraction, 0.2, 0.49);

		if (swinging && !m_bWasSwinging)
			BeginSwing();

		if (swinging)
		{
			UpdateSwing(legPhase);
		}
		else
		{
			if (m_bWasSwinging)
				FinishSwing();

			m_vCurrentIK = m_vPlantedFoot;
		}

		if (m_bReverseKneeSweep && m_Pair.UsesHipGait())
		{
			float span = 0;
			if (moving)
				span = m_Pair.GetSignedForwardSpeed() / Math.Max(m_Pair.GetCadence(), 0.01);
			span = Math.Clamp(span, -2.8, 2.8) * (1.0 - 0.55 * m_fLimp);
			m_fSweepStride += (span - m_fSweepStride) * timeSlice / (timeSlice + 0.09);
		}
		m_bWasSwinging = swinging;
		ApplyIKToAnimation();

		if (DiagMenu.GetBool(SCR_DebugMenuID.DEBUGUI_BFA_MECHCORE_DEBUG_IK))
			ShowDebug(owner);
	}

	//------------------------------------------------------------------------------------------------
	//! Called by BFA_MechLegPair from the mech root frame.
	void TickFromRoot(float timeSlice)
	{
		if (!m_bLegInitialized || timeSlice <= 0)
			return;

		m_iRootDrivenTicks++;
		Tick(GetOwner(), timeSlice);
	}

	//------------------------------------------------------------------------------------------------
	int GetRootDrivenTicks()
	{
		return m_iRootDrivenTicks;
	}

	//------------------------------------------------------------------------------------------------
	//! Called from BFA_MechLegPair after slot children are ready.
	bool InitLeg(BFA_MechLegPair pair, IEntity bodyEntity, bool isLeftLeg)
	{
		if (m_bLegInitialized)
			return true;

		if (!pair || !bodyEntity)
			return false;

		m_Pair = pair;
		m_BodyEntity = bodyEntity;
		m_bIsLeftLeg = isLeftLeg;
		ApplySizeScale();
		if (m_LastBone)
		{
			m_LastBone.Init(GetOwner());
			if (m_bFootRestAtLastBone)
			{
				vector restMat[4];
				m_LastBone.GetModelTransform(restMat);
				m_vFootRestModel = restMat[3];
				m_bFootRestCaptured = true;
				BFA_MechLog.Log(string.Format("[BFA IK REST] %1 sideLeft=%2 J3 model=%3 legOrigin=%4",
					GetOwner(), m_bIsLeftLeg, m_vFootRestModel, GetOwner().GetOrigin()));
			}
		}
		else if (m_bFootRestAtLastBone)
		{
			BFA_MechLog.Log(string.Format("[BFA IK REST] %1: J3 foot rest requested but Last Bone point is missing; using legacy origin", GetOwner()), LogLevel.WARNING);
		}

		m_AnimController = AnimationControllerComponent.Cast(GetOwner().FindComponent(AnimationControllerComponent));
		if (!m_AnimController)
		{
			BFA_MechLog.Log(string.Format("[BFA LEG] %1: no AnimationControllerComponent on the leg prefab - the leg cannot move. Add one with an IK anim graph (see MECH_LEGS_GUIDE.txt).", GetOwner()), LogLevel.WARNING);
			return false;
		}

		vector initPos = GetFootHome();
		m_vPlantedFoot = TraceGroundFromPos(initPos);
		m_vSwingFrom = m_vPlantedFoot;
		m_vSwingTarget = m_vPlantedFoot;
		m_vCurrentIK = m_vPlantedFoot;
		m_bWasSwinging = false;

		m_vIKTargetVars[0] = m_AnimController.BindFloatVariable(m_sTargetVarX);
		m_vIKTargetVars[1] = m_AnimController.BindFloatVariable(m_sTargetVarY);
		m_vIKTargetVars[2] = m_AnimController.BindFloatVariable(m_sTargetVarZ);

		if (m_vIKTargetVars[0] < 0 || m_vIKTargetVars[1] < 0 || m_vIKTargetVars[2] < 0)
			BFA_MechLog.Log(string.Format("[BFA LEG] %1: anim graph has no float variable(s) '%2' '%3' '%4' - the foot will not follow. Add them to your graph or set Leg Rig > Target Var names.", GetOwner(), m_sTargetVarX, m_sTargetVarY, m_sTargetVarZ), LogLevel.WARNING);

		m_bLegInitialized = true;

		if (m_bIsLeftLeg)
			BFA_MechLog.Log(string.Format("[BFA FOOT SOLE] drop=%1", m_fFootSoleDrop));

		// Keep the child active so its animation graph consumes TargetX/Y/Z,
		// but let the mech root own the only gait tick.
		GetOwner().SetFlags(EntityFlags.ACTIVE);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	bool IsInitialized()
	{
		return m_bLegInitialized;
	}

	//------------------------------------------------------------------------------------------------
	void ShowDebug(IEntity owner)
	{
		if (!m_LastBone)
			return;

		if (!m_LastBone.GetOwner())
			m_LastBone.Init(owner);

		vector lastBoneWorldMat[4];
		m_LastBone.GetWorldTransform(lastBoneWorldMat);

		Shape.CreateSphere(COLOR_RED, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, owner.GetOrigin(), 0.1);
		DebugTextWorldSpace.Create(GetGame().GetWorld(), "Leg Origin", DebugTextFlags.ONCE | DebugTextFlags.CENTER | DebugTextFlags.FACE_CAMERA,
			owner.GetOrigin()[0], owner.GetOrigin()[1], owner.GetOrigin()[2]);

		Shape.CreateSphere(COLOR_GREEN, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, m_vPlantedFoot, 0.1);
		DebugTextWorldSpace.Create(GetGame().GetWorld(), "Planted Foot", DebugTextFlags.ONCE | DebugTextFlags.CENTER | DebugTextFlags.FACE_CAMERA,
			m_vPlantedFoot[0], m_vPlantedFoot[1], m_vPlantedFoot[2]);

		Shape.CreateSphere(Color.YELLOW, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, m_vCurrentIK, 0.1);
		Shape.CreateSphere(COLOR_RED, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, lastBoneWorldMat[3], 0.1);
	}

	//------------------------------------------------------------------------------------------------
	override void _WB_AfterWorldUpdate(IEntity owner, float timeSlice)
	{
		ShowDebug(owner);
	}

	//------------------------------------------------------------------------------------------------
	override int _WB_GetAfterWorldUpdateSpecs(IEntity owner, IEntitySource src)
	{
		return EEntityFrameUpdateSpecs.CALL_WHEN_ENTITY_VISIBLE;
	}
}

modded class ArmaReforgerScripted
{
	//------------------------------------------------------------------------------------------------
	override bool OnGameStart()
	{
		DiagMenu.RegisterMenu(SCR_DebugMenuID.DEBUGUI_BFA_MECHCORE_MAIN, "BFA MechCore", "");
		DiagMenu.RegisterBool(SCR_DebugMenuID.DEBUGUI_BFA_MECHCORE_DEBUG_IK, "", "Debug IK", "BFA MechCore");
		DiagMenu.RegisterBool(SCR_DebugMenuID.DEBUGUI_BFA_MECHCORE_DEBUG_IKTARGET, "", "Show IK Target", "BFA MechCore");
		return super.OnGameStart();
	}
}

modded enum SCR_DebugMenuID
{
	DEBUGUI_BFA_MECHCORE_MAIN,
	DEBUGUI_BFA_MECHCORE_DEBUG_IK,
	DEBUGUI_BFA_MECHCORE_DEBUG_IKTARGET,
}
